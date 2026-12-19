#include "StagingArea.hpp"
#include "Repository.hpp"
#include <fstream>
using namespace std;

bool StagingArea::save() {
    ofstream out(Repository::path("staging.txt"));
    if (!out) return false;
    out << "MINIGIT-STAGING 1\n" << queue_.size() << "\n";
    for (auto it = queue_.begin(); it != queue_.end(); ++it)
        out << entryToLine(*it) << "\n";
    return true;
}

bool StagingArea::load() {
    queue_.clear();
    ifstream in(Repository::path("staging.txt"));
    if (!in) return true;

    string line;
    getline(in, line);
    if (line != "MINIGIT-STAGING 1") return false;

    getline(in, line);
    int count;
    try { count = stoi(line); } catch (...) { return false; }

    for (int i = 0; i < count; i++) {
        FileEntry e;
        if (!getline(in, line) || !lineToEntry(line, e)) return false;
        queue_.enqueue(e);
    }
    return true;
}

bool StagingArea::add(const FileEntry& entry) {
    for (auto it = queue_.begin(); it != queue_.end(); ++it) {
        if (it->name == entry.name) {
            *it = entry;
            return false;
        }
    }
    queue_.enqueue(entry);
    return true;
}
