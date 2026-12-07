#include "hook_engine.hpp"
#include "fs_filter.hpp"
#include "prop_spoof.hpp"
#include "pkg_filter.hpp"
#include <dlfcn.h>
#include <sys/mman.h>
#include <unistd.h>
#include <cstdint>
#include <cstring>
#include <android/log.h>
#include <link.h>

#define TAG "HideMaster-Hook"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

// --- Inline PLT/GOT hook utility ---
static void* hookFunc(void* target, void* replacement) {
    // Page-align
    uintptr_t page = (uintptr_t)target & ~(uintptr_t)(getpagesize()-1);
    mprotect((void*)page, getpagesize()*2, PROT_READ|PROT_WRITE|PROT_EXEC);

#if defined(__aarch64__)
    // AArch64: LDR X17, +8; BR X17; <addr>
    uint8_t trampoline[] = {
        0x51, 0x00, 0x00, 0x58,  // LDR X17, +8
        0x20, 0x02, 0x1f, 0xd6,  // BR X17
        0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00
    };
    *reinterpret_cast<uintptr_t*>(trampoline + 8) = (uintptr_t)replacement;
    memcpy(target, trampoline, sizeof(trampoline));
#elif defined(__arm__)
    // ARMv7: LDR PC, [PC, #0]; <addr>
    uint8_t trampoline[] = {
        0x00, 0xf0, 0x9f, 0xe5,  // LDR PC, [PC, #0]
        0x00, 0x00, 0x00, 0x00
    };
    *reinterpret_cast<uintptr_t*>(trampoline + 4) = (uintptr_t)replacement;
    memcpy(target, trampoline, sizeof(trampoline));
#endif

    __builtin___clear_cache((char*)target, (char*)target + 16);
    mprotect((void*)page, getpagesize()*2, PROT_READ|PROT_EXEC);
    return nullptr; // orig saved separately
}

// --- Self-unmap to remove .so from /proc/maps ---
static void selfUnmap() {
    Dl_info info;
    if (!dladdr((void*)selfUnmap, &info)) return;

    // Get size from ELF header
    auto* ehdr = reinterpret_cast<ElfW(Ehdr)*>(info.dli_fbase);
    uintptr_t base = (uintptr_t)info.dli_fbase;
    size_t totalSize = 0;

    auto* phdr = reinterpret_cast<ElfW(Phdr)*>(base + ehdr->e_phoff);
    for (int i = 0; i < ehdr->e_phnum; i++) {
        if (phdr[i].p_type == PT_LOAD) {
            uintptr_t end = phdr[i].p_vaddr + phdr[i].p_memsz;
            if (end > totalSize) totalSize = end;
        }
    }

    // Unmap — hooks remain because they're in target process memory
    munmap(info.dli_fbase, totalSize);
    LOGI("self-unmapped from maps");
}

void HookEngine::init(JNIEnv* env, const HideProfile& profile) {
    LOGI("HookEngine::init for %s", profile.packageName.c_str());

    // 1. Filesystem hooks
    FsFilter::init(profile);

    // Hook openat in libc
    void* libc = dlopen("libc.so", RTLD_NOLOAD);
    if (libc) {
        void* openatPtr = dlsym(libc, "openat");
        if (openatPtr) {
            hookFunc(openatPtr, (void*)hooked_openat);
            LOGI("openat hooked");
        }
        dlclose(libc);
    }

    // 2. Property spoof
    PropSpoof::init();

    // 3. Package filter
    PkgFilter::init(env, profile);

    // 4. Self-unmap (remove from /proc/maps)
    // Delay slightly to ensure hooks are stable
    selfUnmap();
}
