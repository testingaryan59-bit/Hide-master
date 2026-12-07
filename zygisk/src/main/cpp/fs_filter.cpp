#include "fs_filter.hpp"
#include <unistd.h>
#include <fcntl.h>
#include <sys/syscall.h>
#include <string>
#include <vector>
#include <cstring>
#include <android/log.h>
#include <dlfcn.h>

#define TAG "HideMaster-FS"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

static std::vector<std::string> g_blockedPaths;
static std::vector<std::string> g_hiddenPkgs;

// Original syscall pointers
static int (*orig_access)(const char*, int) = nullptr;
static int (*orig_stat)(const char*, struct stat*) = nullptr;

// --- Maps filter: remove zygisk + magisk lines from /proc/self/maps ---
static int create_filtered_maps_fd() {
    // Read real maps
    int realFd = syscall(SYS_openat, AT_FDCWD, "/proc/self/maps", O_RDONLY);
    if (realFd < 0) return realFd;

    // Read content
    char buf[65536] = {};
    ssize_t n = read(realFd, buf, sizeof(buf) - 1);
    close(realFd);
    if (n <= 0) return -1;

    // Filter lines
    std::string filtered;
    filtered.reserve(n);
    char* line = strtok(buf, "\n");
    while (line) {
        std::string l(line);
        bool hide = false;
        // Keywords to remove from maps
        const char* keywords[] = {
            "magisk", "apatch", "ksu", "hidemaster",
            "zygisk", "lspd", "xposed", nullptr
        };
        for (int i = 0; keywords[i]; i++) {
            if (l.find(keywords[i]) != std::string::npos) {
                hide = true;
                break;
            }
        }
        if (!hide) {
            filtered += l;
            filtered += '\n';
        }
        line = strtok(nullptr, "\n");
    }

    // Write to memfd
    int memfd = syscall(SYS_memfd_create, "maps", 0);
    if (memfd < 0) return -1;
    write(memfd, filtered.c_str(), filtered.size());
    lseek(memfd, 0, SEEK_SET);
    return memfd;
}

// --- Open hook: intercept sensitive paths ---
// Hooked via PLT/GOT patching in hook_engine
int hooked_openat(int dirfd, const char* path, int flags, ...) {
    if (!path) goto passthrough;

    // /proc/self/maps → filtered version
    if (strcmp(path, "/proc/self/maps") == 0 ||
        strstr(path, "/proc/self/map_files") != nullptr) {
        int fd = create_filtered_maps_fd();
        if (fd >= 0) {
            LOGI("maps filtered for target app");
            return fd;
        }
        return -1;
    }

    // Block su + root paths → ENOENT
    for (auto& blocked : g_blockedPaths) {
        if (strcmp(path, blocked.c_str()) == 0) {
            errno = ENOENT;
            LOGI("blocked path: %s", path);
            return -1;
        }
    }

    // Block magisk/apatch socket paths
    if (path && (strstr(path, "magisk") || strstr(path, "apatch") ||
                 strstr(path, "ksu") || strstr(path, ".magisk"))) {
        errno = ENOENT;
        return -1;
    }

passthrough:
    va_list args;
    va_start(args, flags);
    mode_t mode = va_arg(args, mode_t);
    va_end(args);
    return syscall(SYS_openat, dirfd, path, flags, mode);
}

void FsFilter::init(const HideProfile& profile) {
    g_blockedPaths = profile.blockedPaths;
    g_hiddenPkgs = profile.hiddenPackages;
    LOGI("FsFilter init for %s", profile.packageName.c_str());
}
