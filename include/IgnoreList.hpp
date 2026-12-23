#pragma once
#include <string>

// The names listed in the file ".minigitignore" (one file name per line;
// empty lines and lines starting with # are skipped).
// The names are sorted once, then isIgnored() uses binary search.
class IgnoreList {
    std::string* names_;
    int count_;
public:
    IgnoreList();
    ~IgnoreList();
    IgnoreList(const IgnoreList&) = delete;
    IgnoreList& operator=(const IgnoreList&) = delete;

    bool load(const std::string& path);    // false if the file does not exist (list stays empty)
    bool isIgnored(const std::string& name) const;
    int size() const { return count_; }
};
