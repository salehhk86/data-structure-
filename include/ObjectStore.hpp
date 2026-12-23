#pragma once
#include <string>

// Every committed file version is saved in .minigit/objects/<checksum>.
// An object is either
//   FULL  : the whole content, or
//   DELTA : only the line differences to a "base" object (the previous
//           version of the same file). To read it, the base is read first
//           and the delta is applied. To keep the chains short, every 10th
//           version in a row is saved FULL again.
// (Objects from older phases are plain copies without header; they can
// still be read.)

// Save a full copy.
bool saveObject(const std::string& filePath, const std::string& checksum);

// Save as a delta against baseChecksum (falls back to a full copy if the
// base is missing, the chain is too long, or the delta is not smaller).
bool saveObjectDelta(const std::string& filePath, const std::string& checksum,
                     const std::string& baseChecksum);

// Read the full content of an object (follows the delta chain).
bool readObject(const std::string& checksum, std::string& content);

// Write the content of an object to a file in the working folder.
bool restoreObject(const std::string& checksum, const std::string& destPath);

// Information about the object file itself (used by gc and the objects command).
bool readObjectHeader(const std::string& checksum, bool& isDelta, std::string& base,
                      long long& diskSize);
