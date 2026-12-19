#include "FileEntry.hpp"
using namespace std;

string entryToLine(const FileEntry& e) {
    return to_string(e.size) + "\t" + e.checksum + "\t" + e.name;
}

bool lineToEntry(const string& line, FileEntry& e) {
    size_t t1 = line.find('\t');
    if (t1 == string::npos) return false;
    size_t t2 = line.find('\t', t1 + 1);
    if (t2 == string::npos) return false;
    try {
        e.size = stoll(line.substr(0, t1));
    } catch (...) {
        return false;
    }
    e.checksum = line.substr(t1 + 1, t2 - t1 - 1);
    e.name = line.substr(t2 + 1);   // name is last, so spaces are fine
    return true;
}
