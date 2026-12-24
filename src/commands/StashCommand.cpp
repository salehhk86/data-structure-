#include "BranchList.hpp"
#include "Checksum.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "EntryIO.hpp"
#include "History.hpp"
#include "ObjectStore.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include "StashStore.hpp"
#include "UndoStore.hpp"
#include <ctime>
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

static bool inQueue(Queue<FileEntry>& q, const string& name) {
    for (auto it = q.begin(); it != q.end(); ++it)
        if (it->name == name) return true;
    return false;
}

static bool inNames(Queue<string>& q, const string& name) {
    for (auto it = q.begin(); it != q.end(); ++it)
        if (*it == name) return true;
    return false;
}

// name + size + checksum of the file as it is right now
static FileEntry currentState(const string& name) {
    FileEntry e;
    e.name = name;
    e.size = (long long)fs::file_size(name);
    e.checksum = computeChecksum(name);
    return e;
}

// stash and pop change the queue and the files in a way undo cannot reverse,
// so the undo history is cleared (otherwise old records would not match).
static void clearUndoHistory() {
    UndoStore undo;
    undo.load();
    if (!undo.empty()) {
        undo.clear();
        undo.save();
        cout << "note: undo history was cleared\n";
    }
}

// minigit stash : push the current state on the stack
static int stashPush() {
    CommitStore store;
    BranchList branches;
    StagingArea staging;
    StashStore stash;
    if (!store.load() || !branches.load(store) || !staging.load() || !stash.load()) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();
    Commit* cur = currentCommit(head, branches, store);

    StashEntry* e = new StashEntry();
    e->timestamp = (long long)time(nullptr);
    copyEntries(staging.entries(), e->staged);

    // 1. staged files that still exist
    Queue<FileEntry>& q = staging.entries();
    for (auto it = q.begin(); it != q.end(); ++it)
        if (fs::is_regular_file(it->name)) e->saved.enqueue(currentState(it->name));

    // 2. tracked files that were changed. A tracked file is every file that appears
    //    somewhere in the history of the current commit; its newest version is compared.
    Queue<string> checked;
    for (Commit* c = cur; c != nullptr; c = c->parent) {
        for (auto it = c->files.begin(); it != c->files.end(); ++it) {
            if (inNames(checked, it->name)) continue;      // an older version of a file we know
            checked.enqueue(it->name);
            if (!fs::is_regular_file(it->name) || inQueue(e->saved, it->name)) continue;
            if (computeChecksum(it->name) != it->checksum)
                e->saved.enqueue(currentState(it->name));
        }
    }

    if (e->staged.empty() && e->saved.empty()) {
        cout << "No local changes to save\n";
        delete e;
        return 0;
    }

    // save a copy of the content of every file
    for (auto it = e->saved.begin(); it != e->saved.end(); ++it) {
        if (!saveObject(it->name, it->checksum)) {
            cerr << "error: cannot save a copy of '" << it->name << "'\n";
            delete e;
            return 1;
        }
    }

    // put the tracked files back to their committed version, empty the queue
    int stagedCount = e->staged.size();
    int savedCount = e->saved.size();
    for (auto it = e->saved.begin(); it != e->saved.end(); ++it) {
        const FileEntry* committed = findFileVersion(cur, it->name);
        if (committed != nullptr) restoreObject(committed->checksum, it->name);
    }
    staging.entries().clear();
    stash.push(e);

    if (!stash.save() || !staging.save()) {
        cerr << "error: cannot write repository data\n";
        return 1;
    }
    clearUndoHistory();
    cout << "Saved working state (" << stagedCount << " staged, " << savedCount
         << " file(s) saved). Stash size: " << stash.size() << "\n";
    return 0;
}

// minigit stash pop : take the top of the stack and apply it
static int stashPop() {
    StagingArea staging;
    StashStore stash;
    if (!staging.load() || !stash.load()) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }

    StashEntry* e = stash.pop();
    if (e == nullptr) {
        cerr << "error: no stash entries to pop\n";
        return 1;
    }

    for (auto it = e->saved.begin(); it != e->saved.end(); ++it) {
        if (!restoreObject(it->checksum, it->name)) {
            cerr << "error: cannot restore '" << it->name << "'\n";
            stash.push(e);   // put it back, nothing is lost
            return 1;
        }
    }
    for (auto it = e->staged.begin(); it != e->staged.end(); ++it)
        staging.add(*it);

    int stagedCount = e->staged.size();
    int savedCount = e->saved.size();
    delete e;

    if (!staging.save() || !stash.save()) {
        cerr << "error: cannot write repository data\n";
        return 1;
    }
    clearUndoHistory();
    cout << "Restored working state (" << stagedCount << " staged, " << savedCount
         << " file(s) restored). Stash size: " << stash.size() << "\n";
    return 0;
}

// minigit stash list : show the stack from top to bottom
static int stashList() {
    StashStore stash;
    if (!stash.load()) {
        cerr << "error: stash file is corrupted\n";
        return 1;
    }
    if (stash.empty()) {
        cout << "Stash is empty.\n";
        return 0;
    }
    int index = 0;
    for (auto it = stash.entries().begin(); it != stash.entries().end(); ++it) {
        StashEntry* e = *it;
        time_t t = (time_t)e->timestamp;
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
        cout << "stash@{" << index << "}: " << buf << " (" << e->staged.size()
             << " staged, " << e->saved.size() << " saved)\n";
        index++;
    }
    return 0;
}

// minigit stash | minigit stash pop | minigit stash list
int cmdStash(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;
    string sub = (argc > 0) ? argv[0] : "";
    if (sub == "") return stashPush();
    if (sub == "pop") return stashPop();
    if (sub == "list") return stashList();
    cerr << "usage: minigit stash [pop | list]\n";
    return 1;
}
