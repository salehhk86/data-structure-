#include "CommitStore.hpp"
#include "Repository.hpp"
#include <ctime>
#include <fstream>
#include <sstream>
using namespace std;

CommitStore::CommitStore() : head_(nullptr), nextId_(1), count_(0) {}

CommitStore::~CommitStore() { clear(); }

void CommitStore::clear() {
    while (head_ != nullptr) {
        Commit* n = head_;
        head_ = n->nextAll;
        delete n;
    }
    count_ = 0;
}

Commit* CommitStore::find(int id) const {
    for (Commit* c = head_; c != nullptr; c = c->nextAll)
        if (c->id == id) return c;
    return nullptr;
}

Commit* CommitStore::create(const string& message, Queue<FileEntry>& staged, Commit* parent,
                            Commit* parent2) {
    Commit* c = new Commit();
    c->id = nextId_++;
    c->message = message;
    c->timestamp = (long long)time(nullptr);
    while (!staged.empty())                 // empty the staging queue
        c->files.enqueue(staged.dequeue());
    c->parent = parent;
    c->parentId = (parent != nullptr) ? parent->id : 0;
    c->parent2 = parent2;
    c->parent2Id = (parent2 != nullptr) ? parent2->id : 0;

    c->nextAll = head_;                     // newest commit goes first
    head_ = c;
    count_++;
    return c;
}

bool CommitStore::removeNewest(int id) {
    if (head_ == nullptr || head_->id != id) return false;
    Commit* n = head_;
    head_ = n->nextAll;
    delete n;
    count_--;
    nextId_ = id;   // the id can be used again
    return true;
}

int CommitStore::removeUnreachable(const bool* reachable) {
    int removed = 0;
    Commit* prev = nullptr;
    Commit* c = head_;
    while (c != nullptr) {
        Commit* next = c->nextAll;
        if (!reachable[c->id]) {
            if (prev == nullptr) head_ = next;
            else prev->nextAll = next;
            delete c;
            count_--;
            removed++;
        } else {
            prev = c;
        }
        c = next;
    }
    return removed;
}

bool CommitStore::save() const {
    ofstream out(Repository::path("commits.txt"));
    if (!out) return false;
    out << "MINIGIT-COMMITS 1\n" << nextId_ << "\n" << count_ << "\n";
    for (Commit* c = head_; c != nullptr; c = c->nextAll) {
        out << "commit " << c->id << " " << c->parentId << " " << c->parent2Id << " "
            << c->timestamp << "\n";
        out << "message " << c->message << "\n";
        out << "files " << c->files.size() << "\n";
        for (auto it = c->files.begin(); it != c->files.end(); ++it)
            out << entryToLine(*it) << "\n";
    }
    return true;
}

bool CommitStore::load() {
    clear();
    ifstream in(Repository::path("commits.txt"));
    if (!in) return true;

    string line;
    getline(in, line);
    if (line != "MINIGIT-COMMITS 1") return false;

    int total;
    try {
        getline(in, line);
        nextId_ = stoi(line);
        getline(in, line);
        total = stoi(line);
    } catch (...) {
        return false;
    }

    // Pass 1: read every commit and put it in the list (same order as the file).
    Commit* tail = nullptr;
    for (int i = 0; i < total; i++) {
        Commit* c = new Commit();
        string word;
        int fileCount = 0;

        if (!getline(in, line)) { delete c; return false; }
        istringstream header(line);
        header >> word;
        long long nums[4];
        int cnt = 0;
        while (cnt < 4 && header >> nums[cnt]) cnt++;
        if (word != "commit" || cnt < 3) { delete c; return false; }
        c->id = (int)nums[0];
        c->parentId = (int)nums[1];
        if (cnt == 4) {                     // new format: with the second parent
            c->parent2Id = (int)nums[2];
            c->timestamp = nums[3];
        } else {                            // old format (before phase 5)
            c->timestamp = nums[2];
        }

        getline(in, line);
        c->message = (line.size() >= 8) ? line.substr(8) : "";   // skip "message "

        getline(in, line);
        istringstream filesLine(line);
        filesLine >> word >> fileCount;

        for (int k = 0; k < fileCount; k++) {
            FileEntry e;
            if (!getline(in, line) || !lineToEntry(line, e)) { delete c; return false; }
            c->files.enqueue(e);
        }

        if (tail == nullptr) head_ = c;
        else tail->nextAll = c;
        tail = c;
        count_++;
    }

    // Pass 2: ids -> pointers. Every commit finds its parent by id.
    for (Commit* c = head_; c != nullptr; c = c->nextAll) {
        if (c->parentId != 0) {
            c->parent = find(c->parentId);
            if (c->parent == nullptr) return false;
        }
        if (c->parent2Id != 0) {
            c->parent2 = find(c->parent2Id);
            if (c->parent2 == nullptr) return false;
        }
    }
    return true;
}
