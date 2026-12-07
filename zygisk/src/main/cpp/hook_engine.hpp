#pragma once
#include "config_reader.hpp"
#include <jni.h>

class HookEngine {
public:
    static void init(JNIEnv* env, const HideProfile& profile);
};
