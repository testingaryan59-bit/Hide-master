#include "zygisk.hpp"
#include "hook_engine.hpp"
#include "config_reader.hpp"
#include <android/log.h>
#include <string>
#include <cstring>

#define TAG "HideMaster"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

using zygisk::Api;
using zygisk::AppSpecializeArgs;
using zygisk::ServerSpecializeArgs;

class HideMasterModule : public zygisk::ModuleBase {
public:
    void onLoad(Api* api, JNIEnv* env) override {
        this->api = api;
        this->env = env;
        LOGI("HideMaster loaded");
    }

    void preAppSpecialize(AppSpecializeArgs* args) override {
        if (!args->nice_name) return;
        const char* pkg = env->GetStringUTFChars(args->nice_name, nullptr);
        if (!pkg) return;

        pkgName = pkg;
        env->ReleaseStringUTFChars(args->nice_name, pkg);

        if (ConfigReader::hasProfile(pkgName.c_str())) {
            profile = ConfigReader::loadProfile(pkgName.c_str());
            shouldHide = true;
            LOGI("will hide for: %s", pkgName.c_str());
        }
    }

    void postAppSpecialize(const AppSpecializeArgs* args) override {
        if (!shouldHide) return;
        LOGI("activating hooks for: %s", pkgName.c_str());
        HookEngine::init(env, profile);
    }

    void preServerSpecialize(ServerSpecializeArgs* args) override {
        // Don't touch system_server
    }

private:
    Api* api = nullptr;
    JNIEnv* env = nullptr;
    std::string pkgName;
    HideProfile profile;
    bool shouldHide = false;
};

REGISTER_ZYGISK_MODULE(HideMasterModule)
