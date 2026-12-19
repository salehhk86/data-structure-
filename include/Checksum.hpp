#pragma once
#include <string>

// FNV-1a 64-bit hash of the file content, as 16 hex characters.
// Returns "" if the file cannot be opened.
std::string computeChecksum(const std::string& path);
