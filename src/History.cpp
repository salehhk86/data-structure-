#include "History.hpp"
#include "Dag.hpp"
#include "ObjectStore.hpp"
#include <iostream>
using namespace std;

Commit* currentCommit(const HeadInfo& head, const BranchList& branches, const CommitStore& store) {
    if (head.detached) return store.find(head.commitId);
    Branch* b = branches.find(head.branch);
    return (b != nullptr) ? b->tip : nullptr;
}

Commit* findInHistory(Commit* start, int id, int maxId) {
    bool* visited = new bool[maxId + 1]();
    Commit* found = dfsFind(start, id, visited);
    delete[] visited;
    return found;
}

Commit* findReachable(const HeadInfo& head, const BranchList& branches,
                      const CommitStore& store, int id) {
    int maxId = store.maxId();
    Commit* found = findInHistory(currentCommit(head, branches, store), id, maxId);
    if (found != nullptr) return found;

    for (Branch* b = branches.first(); b != nullptr; b = b->next) {
        found = findInHistory(b->tip, id, maxId);
        if (found != nullptr) return found;
    }
    return nullptr;
}

const FileEntry* findFileVersion(Commit* tip, const string& name) {
    for (Commit* c = tip; c != nullptr; c = c->parent) {
        for (auto it = c->files.begin(); it != c->files.end(); ++it)
            if (it->name == name) return &(*it);
    }
    return nullptr;
}

bool restoreCommitFiles(Commit* c) {
    for (auto it = c->files.begin(); it != c->files.end(); ++it) {
        if (!restoreObject(it->checksum, it->name)) {
            cerr << "error: cannot restore '" << it->name << "'\n";
            return false;
        }
    }
    return true;
}

static bool contains(Queue<string>& q, const string& s) {
    for (auto it = q.begin(); it != q.end(); ++it)
        if (*it == s) return true;
    return false;
}

bool restoreHistoryFiles(Commit* tip) {
    Queue<string> done;   // names that were already restored (newest version wins)
    for (Commit* c = tip; c != nullptr; c = c->parent) {
        for (auto it = c->files.begin(); it != c->files.end(); ++it) {
            if (contains(done, it->name)) continue;
            if (!restoreObject(it->checksum, it->name)) {
                cerr << "error: cannot restore '" << it->name << "'\n";
                return false;
            }
            done.enqueue(it->name);
        }
    }
    return true;
}
