#pragma once
#include <string>

// Metadata of one file: name, size and checksum.
struct FileEntry {
    std::string name;
    long long size = 0;
    std::string checksum;
};

// One line of text per entry:  size<TAB>checksum<TAB>name
std::string entryToLine(const FileEntry& e);
bool lineToEntry(const std::string& line, FileEntry& e);
