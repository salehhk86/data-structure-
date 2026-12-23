#pragma once
#include <string>

// FNV-1a 64-bit hash, as 16 hex characters.
// Of a file (returns "" if the file cannot be opened) ...
std::string computeChecksum(const std::string& path);
// ... or of a string in memory.
std::string computeChecksumOfData(const std::string& data);
