#pragma once
#include <string>

// Delta storage: instead of a full copy of a new version of a file we keep
// only the line differences to the previous version.
//
// A delta (the "body") looks like this:
//   <endsWithNewline 0/1> <numberOfOperations>
//   =k          keep the next k lines of the OLD file
//   -k          skip the next k lines of the OLD file
//   +k          add k new lines, each written as:  L <length>\n<bytes>\n
//
// The differences are found with the LCS (longest common subsequence)
// algorithm and dynamic programming, O(n*m) for n and m lines.

// false if the files are too big for the table (then a full copy is used)
bool createDelta(const std::string& oldContent, const std::string& newContent, std::string& body);

// false if the delta does not fit the old content (corrupted)
bool applyDelta(const std::string& oldContent, const std::string& body, std::string& result);
