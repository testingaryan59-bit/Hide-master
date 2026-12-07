#pragma once
#include "config_reader.hpp"

class FsFilter {
public:
    static void init(const HideProfile& profile);
};

// Called from hook_engine PLT hooks
int hooked_openat(int dirfd, const char* path, int flags, ...);
