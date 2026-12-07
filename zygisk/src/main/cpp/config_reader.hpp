#pragma once
#include <string>
#include <vector>

struct HideProfile {
    std::string packageName;
    bool enabled = false;
    bool hideRoot = true;
    bool mountIsolate = true;
    bool mapsFilter = true;
    bool fdFilter = true;
    std::vector<std::string> hiddenPackages;
    std::vector<std::string> blockedPaths;
};

class ConfigReader {
public:
    static bool hasProfile(const char* pkg);
    static HideProfile loadProfile(const char* pkg);
};
