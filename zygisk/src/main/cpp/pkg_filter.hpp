#pragma once
#include "config_reader.hpp"
#include <jni.h>

class PkgFilter {
public:
    static void init(JNIEnv* env, const HideProfile& profile);
};
