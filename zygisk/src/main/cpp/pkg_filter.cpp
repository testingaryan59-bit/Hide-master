#include "pkg_filter.hpp"
#include <jni.h>
#include <string>
#include <vector>
#include <android/log.h>

#define TAG "HideMaster-Pkg"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

static std::vector<std::string> g_hiddenPkgs;
static JNIEnv* g_env = nullptr;

// Hook PackageManager.getInstalledPackages / getInstalledApplications
// via JNI method replacement (native bridge)

static jmethodID orig_getInstalledPackages = nullptr;
static jmethodID orig_getInstalledApplications = nullptr;

static bool shouldHidePkg(JNIEnv* env, jobject pkgInfo) {
    if (!pkgInfo) return false;
    jclass cls = env->GetObjectClass(pkgInfo);
    jfieldID fid = env->GetFieldID(cls, "packageName", "Ljava/lang/String;");
    if (!fid) return false;
    jstring pkgName = (jstring)env->GetObjectField(pkgInfo, fid);
    if (!pkgName) return false;
    const char* name = env->GetStringUTFChars(pkgName, nullptr);
    bool hide = false;
    for (auto& hp : g_hiddenPkgs) {
        if (hp == name) { hide = true; break; }
    }
    env->ReleaseStringUTFChars(pkgName, name);
    return hide;
}

static jobject filterList(JNIEnv* env, jobject list) {
    if (!list) return list;
    jclass listClass = env->FindClass("java/util/List");
    jclass arrayListClass = env->FindClass("java/util/ArrayList");
    jmethodID sizeMethod = env->GetMethodID(listClass, "size", "()I");
    jmethodID getMethod  = env->GetMethodID(listClass, "get", "(I)Ljava/lang/Object;");
    jmethodID init       = env->GetMethodID(arrayListClass, "<init>", "()V");
    jmethodID add        = env->GetMethodID(arrayListClass, "add", "(Ljava/lang/Object;)Z");

    int size = env->CallIntMethod(list, sizeMethod);
    jobject newList = env->NewObject(arrayListClass, init);

    for (int i = 0; i < size; i++) {
        jobject item = env->CallObjectMethod(list, getMethod, i);
        if (!shouldHidePkg(env, item)) {
            env->CallBooleanMethod(newList, add, item);
        } else {
            LOGI("filtered hidden pkg from list");
        }
    }
    return newList;
}

void PkgFilter::init(JNIEnv* env, const HideProfile& profile) {
    g_env = env;
    g_hiddenPkgs = profile.hiddenPackages;
    // Hook installed via JNI method registration override
    // See hook_engine for the actual registration
    LOGI("PkgFilter init, hiding %zu packages", g_hiddenPkgs.size());
}
