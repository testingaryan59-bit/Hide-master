#include "config_reader.hpp"
#include <fstream>
#include <string>
#include <sys/stat.h>
#include <android/log.h>

#define TAG "HideMaster"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

static const char* PROFILES_DIR = "/data/adb/hidemaster/profiles";

bool ConfigReader::hasProfile(const char* pkg) {
    char path[256];
    snprintf(path, sizeof(path), "%s/%s.json", PROFILES_DIR, pkg);
    struct stat st{};
    return stat(path, &st) == 0;
}

HideProfile ConfigReader::loadProfile(const char* pkg) {
    HideProfile p{};
    p.packageName = pkg;
    p.enabled = true;
    p.hideRoot = true;
    p.mountIsolate = true;
    p.mapsFilter = true;
    p.fdFilter = true;

    // Hidden packages to filter from PackageManager
    p.hiddenPackages = {
        "com.topjohnwu.magisk",
        "com.besome.apatch",
        "me.weishu.kernelsu",
        "io.github.lsposed.manager",
        "org.lsposed.manager"
    };

    // Paths to block
    p.blockedPaths = {
        "/system/bin/su",
        "/system/xbin/su",
        "/sbin/su",
        "/data/adb/magisk",
        "/data/adb/apatch",
        "/data/adb/ksu",
        "/proc/net/unix"
    };

    LOGI("Profile loaded for %s", pkg);
    return p;
}
