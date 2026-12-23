#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "Dag.hpp"
#include "ObjectStore.hpp"
#include "Repository.hpp"
#include "StashStore.hpp"
#include "UndoStore.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

static bool contains(Queue<string>& q, const string& s) {
    for (auto it = q.begin(); it != q.end(); ++it)
        if (*it == s) return true;
    return false;
}

static void addKeep(Queue<string>& keep, const string& checksum) {
    if (!contains(keep, checksum)) keep.enqueue(checksum);
}

// minigit gc: garbage collection
//  1. commits that no branch can reach (orphans) are deleted (graph traversal),
//  2. objects that no remaining commit or stash needs are deleted.
int cmdGc(int, char**) {
    if (!Repository::requireInit()) return 1;

    CommitStore store;
    BranchList branches;
    StashStore stash;
    if (!store.load() || !branches.load(store) || !stash.load()) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();

    // 1. mark everything that can be reached from a branch (or from a detached HEAD)
    bool* reachable = new bool[store.maxId() + 1]();
    for (Branch* b = branches.first(); b != nullptr; b = b->next)
        markAncestors(b->tip, reachable);
    if (head.detached) markAncestors(store.find(head.commitId), reachable);

    int removedCommits = store.removeUnreachable(reachable);
    delete[] reachable;

    // 2. which objects are still needed?
    Queue<string> keep;
    for (Commit* c = store.first(); c != nullptr; c = c->nextAll)
        for (auto it = c->files.begin(); it != c->files.end(); ++it)
            addKeep(keep, it->checksum);
    for (auto s = stash.entries().begin(); s != stash.entries().end(); ++s) {
        StashEntry* e = *s;
        for (auto it = e->saved.begin(); it != e->saved.end(); ++it)
            addKeep(keep, it->checksum);
    }
    // a delta object needs its base object too (and the base may need another base ...)
    // New entries are added at the end of the queue while we walk through it,
    // so the loop also visits them.
    for (auto it = keep.begin(); it != keep.end(); ++it) {
        bool isDelta;
        string base;
        long long size;
        if (readObjectHeader(*it, isDelta, base, size) && isDelta) addKeep(keep, base);
    }

    // 3. delete the other objects
    Queue<string> unused;
    string dir = Repository::path("objects");
    for (auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        string name = entry.path().filename().string();
        if (!contains(keep, name)) unused.enqueue(name);
    }
    int removedObjects = 0;
    for (auto it = unused.begin(); it != unused.end(); ++it) {
        error_code ec;
        if (fs::remove(dir + "/" + *it, ec)) removedObjects++;
    }

    if (removedCommits == 0 && removedObjects == 0) {
        cout << "Nothing to collect.\n";
        return 0;
    }
    if (removedCommits > 0 && !store.save()) {
        cerr << "error: cannot write commits file\n";
        return 1;
    }
    UndoStore undo;
    undo.load();
    if (!undo.empty()) {            // old records may point to deleted commits
        undo.clear();
        undo.save();
        cout << "note: undo history was cleared\n";
    }
    cout << "Garbage collection: removed " << removedCommits << " commit(s) and "
         << removedObjects << " object(s).\n";
    return 0;
}
