#pragma once
#include <string>

// Saved copies of committed files live in .minigit/objects/<checksum>.
// Two files with the same content share the same copy.
bool saveObject(const std::string& filePath, const std::string& checksum);
bool restoreObject(const std::string& checksum, const std::string& destPath);
