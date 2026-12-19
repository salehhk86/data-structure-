#pragma once
#include <string>

// What HEAD points to: a branch (normal) or one commit (detached).
struct HeadInfo {
    bool detached = false;
    std::string branch = "master";
    int commitId = 0;
};

// Helper functions for the hidden ".minigit" folder.
class Repository {
public:
    static std::string dirName();                       // ".minigit"
    static std::string path(const std::string& name);   // ".minigit/<name>"
    static bool isInitialized();
    static bool init();            // false if it already exists
    static bool requireInit();     // prints an error if not initialized

    static HeadInfo readHead();
    static void writeHead(const HeadInfo& h);
};
