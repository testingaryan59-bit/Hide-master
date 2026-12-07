#include "prop_spoof.hpp"
#include <sys/system_properties.h>
#include <cstring>
#include <android/log.h>
#include <dlfcn.h>

#define TAG "HideMaster-Prop"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

// Intercept __system_property_read_callback to spoof props
static void (*orig_prop_read_cb)(const prop_info*, void(*)(void*, const char*, const char*, uint32_t), void*) = nullptr;

struct PropOverride {
    const char* key;
    const char* value;
};

static const PropOverride PROP_OVERRIDES[] = {
    {"ro.build.tags",        "release-keys"},
    {"ro.debuggable",        "0"},
    {"ro.secure",            "1"},
    {"ro.build.type",        "user"},
    {"ro.build.selinux",     "1"},
    {nullptr, nullptr}
};

struct CallbackWrapper {
    void (*orig)(void*, const char*, const char*, uint32_t);
    void* cookie;
};

static void prop_callback_hook(void* cookie, const char* name, const char* value, uint32_t serial) {
    auto* w = reinterpret_cast<CallbackWrapper*>(cookie);

    // Check if we should spoof this prop
    for (int i = 0; PROP_OVERRIDES[i].key; i++) {
        if (name && strcmp(name, PROP_OVERRIDES[i].key) == 0) {
            LOGI("spoofing prop %s: %s -> %s", name, value, PROP_OVERRIDES[i].value);
            w->orig(w->cookie, name, PROP_OVERRIDES[i].value, serial);
            delete w;
            return;
        }
    }
    w->orig(w->cookie, name, value, serial);
    delete w;
}

static void hooked_prop_read_cb(
    const prop_info* pi,
    void (*callback)(void*, const char*, const char*, uint32_t),
    void* cookie)
{
    auto* w = new CallbackWrapper{callback, cookie};
    if (orig_prop_read_cb) {
        orig_prop_read_cb(pi, prop_callback_hook, w);
    }
}

void PropSpoof::init() {
    // Hook __system_property_read_callback via GOT
    void* libc = dlopen("libc.so", RTLD_NOLOAD);
    if (!libc) return;

    orig_prop_read_cb = reinterpret_cast<decltype(orig_prop_read_cb)>(
        dlsym(libc, "__system_property_read_callback")
    );
    // Actual PLT hook done in hook_engine
    LOGI("PropSpoof init done, orig=%p", orig_prop_read_cb);
    dlclose(libc);
}
