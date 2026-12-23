#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "Dag.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include "UndoStore.hpp"
#include <iostream>
using namespace std;

static bool hasName(Queue<string>& q, const string& s) {
    for (auto it = q.begin(); it != q.end(); ++it)
        if (*it == s) return true;
    return false;
}

// all file names that appear on the first-parent line of 'tip'
static void collectNames(Queue<string>& names, Commit* tip) {
    for (Commit* c = tip; c != nullptr; c = c->parent)
        for (auto it = c->files.begin(); it != c->files.end(); ++it)
            if (!hasName(names, it->name)) names.enqueue(it->name);
}

static string checksumOf(Commit* tip, const string& name) {
    const FileEntry* e = findFileVersion(tip, name);
    return (e != nullptr) ? e->checksum : "";
}

// The history changes in a way 'undo' cannot reverse, so its history is cleared.
static void clearUndoHistory() {
    UndoStore undo;
    undo.load();
    if (!undo.empty()) {
        undo.clear();
        undo.save();
        cout << "note: undo history was cleared\n";
    }
}

// minigit merge <branch>   (merge <branch> into the current branch)
int cmdMerge(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;
    if (argc < 1) {
        cerr << "usage: minigit merge <branch>\n";
        return 1;
    }

    CommitStore store;
    BranchList branches;
    StagingArea staging;
    if (!store.load() || !branches.load(store) || !staging.load()) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }

    HeadInfo head = Repository::readHead();
    if (head.detached) {
        cerr << "error: HEAD is detached. Use 'minigit checkout <branch>' first.\n";
        return 1;
    }
    string otherName = argv[0];
    Branch* cur = branches.find(head.branch);
    Branch* other = branches.find(otherName);
    if (cur == nullptr) {
        cerr << "error: branch '" << head.branch << "' not found\n";
        return 1;
    }
    if (other == nullptr) {
        cerr << "error: branch '" << otherName << "' not found\n";
        return 1;
    }
    if (cur == other) {
        cerr << "error: cannot merge a branch into itself\n";
        return 1;
    }
    if (!staging.entries().empty()) {
        cerr << "error: the staging area is not empty (commit or stash first)\n";
        return 1;
    }

    Commit* a = cur->tip;     // our last commit
    Commit* b = other->tip;   // their last commit
    if (b == nullptr) {
        cout << "Already up to date.\n";
        return 0;
    }

    // 1. DFS: find the best common ancestor
    Commit* base = findMergeBase(a, b, store.maxId());

    if (base == b) {                               // their commits are already in ours
        cout << "Already up to date.\n";
        return 0;
    }

    if (a == nullptr || base == a) {               // fast-forward: our branch just moves
        if (!restoreHistoryFiles(b)) return 1;
        cur->tip = b;
        if (!branches.save()) {
            cerr << "error: cannot write branches file\n";
            return 1;
        }
        clearUndoHistory();
        cout << "Fast-forward: branch '" << head.branch << "' is now at commit " << b->id << "\n";
        return 0;
    }

    // 2. three-way merge of every file name (base / ours / theirs)
    Queue<string> names;
    collectNames(names, a);
    collectNames(names, b);
    collectNames(names, base);

    Queue<FileEntry> taken;        // files that only THEY changed: they go into the merge commit
    Queue<string> conflicts;       // files that BOTH changed in different ways
    for (auto it = names.begin(); it != names.end(); ++it) {
        string c0 = checksumOf(base, *it);
        string c1 = checksumOf(a, *it);
        string c2 = checksumOf(b, *it);
        if (c1 == c2) continue;                    // same in both
        if (c2 == c0) continue;                    // only we changed it: keep ours
        if (c1 == c0) {                            // only they changed it: take theirs
            const FileEntry* e = findFileVersion(b, *it);
            if (e != nullptr) taken.enqueue(*e);
            continue;
        }
        conflicts.enqueue(*it);                    // both changed it
    }

    if (!conflicts.empty()) {
        cerr << "CONFLICT: these files were changed in both branches:\n";
        for (auto it = conflicts.begin(); it != conflicts.end(); ++it)
            cerr << "  " << *it << "\n";
        cerr << "Merge aborted, nothing was changed.\n";
        return 1;
    }

    // 3. merge commit with two parents
    int takenCount = taken.size();
    string message = "Merge branch '" + otherName + "' into '" + head.branch + "'";
    Commit* m = store.create(message, taken, a, b);
    cur->tip = m;
    if (!restoreCommitFiles(m)) return 1;
    if (!store.save() || !branches.save()) {
        cerr << "error: cannot write repository data\n";
        return 1;
    }
    clearUndoHistory();
    cout << "Merge commit " << m->id << " (parents " << a->id << " and " << b->id << "), "
         << takenCount << " file(s) taken from '" << otherName << "'\n";
    return 0;
}
