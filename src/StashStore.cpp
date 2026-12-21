#include "StashStore.hpp"
#include "EntryIO.hpp"
#include "Repository.hpp"
#include <fstream>
#include <sstream>
using namespace std;

StashStore::~StashStore() {
    while (!stack_.empty()) delete stack_.pop();
}

StashEntry* StashStore::pop() {
    if (stack_.empty()) return nullptr;
    return stack_.pop();
}

bool StashStore::save() {
    ofstream out(Repository::path("stash.txt"));
    if (!out) return false;
    out << "MINIGIT-STASH 1\n" << stack_.size() << "\n";
    for (auto it = stack_.begin(); it != stack_.end(); ++it) {   // top first
        StashEntry* e = *it;
        out << "stash " << e->timestamp << "\n";
        out << "staged " << e->staged.size() << "\n";
        writeEntries(out, e->staged);
        out << "saved " << e->saved.size() << "\n";
        writeEntries(out, e->saved);
    }
    return true;
}

bool StashStore::load() {
    while (!stack_.empty()) delete stack_.pop();
    ifstream in(Repository::path("stash.txt"));
    if (!in) return true;

    string line;
    getline(in, line);
    if (line != "MINIGIT-STASH 1") return false;

    int total;
    try {
        getline(in, line);
        total = stoi(line);
    } catch (...) {
        return false;
    }

    // The file lists the top first. Pushing them in that order into a
    // temporary stack reverses them, so we need a second move to fix it.
    Stack<StashEntry*> tmp;
    bool ok = true;
    for (int i = 0; i < total && ok; i++) {
        StashEntry* e = new StashEntry();
        string word;
        int n = 0;

        getline(in, line);
        istringstream h(line);
        h >> word >> e->timestamp;
        ok = (word == "stash");

        if (ok) {
            getline(in, line);
            istringstream s1(line);
            s1 >> word >> n;
            ok = (word == "staged") && readEntries(in, e->staged, n);
        }
        if (ok) {
            getline(in, line);
            istringstream s2(line);
            s2 >> word >> n;
            ok = (word == "saved") && readEntries(in, e->saved, n);
        }

        if (ok) tmp.push(e);
        else delete e;
    }
    if (!ok) {
        while (!tmp.empty()) delete tmp.pop();
        return false;
    }
    while (!tmp.empty()) stack_.push(tmp.pop());   // bottom first, top last
    return true;
}
