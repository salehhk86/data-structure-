#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "EntryIO.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include "UndoStore.hpp"
#include <iostream>
using namespace std;

// Each function reverses one kind of command. It returns false (and prints
// an error) if the repository changed so that the undo is not possible.

static bool undoAdd(UndoRecord* r, StagingArea& staging) {
    staging.entries().clear();
    copyEntries(r->staged, staging.entries());
    if (!staging.save()) {
        cerr << "error: cannot write staging file\n";
        return false;
    }
    cout << "Undid add (staging area restored, " << staging.entries().size() << " file(s))\n";
    return true;
}

static bool undoCommit(UndoRecord* r, CommitStore& store, BranchList& branches,
                       StagingArea& staging, const HeadInfo& head) {
    Branch* b = branches.find(r->branch);
    Commit* c = store.find(r->commitId);
    if (b == nullptr || c == nullptr || b->tip != c) {
        cerr << "error: cannot undo commit: the history has changed\n";
        return false;
    }
    if (head.detached && head.commitId == c->id) {
        cerr << "error: cannot undo commit: HEAD points to it\n";
        return false;
    }
    for (Branch* x = branches.first(); x != nullptr; x = x->next) {
        if (x != b && x->tip == c) {
            cerr << "error: cannot undo commit: branch '" << x->name << "' points to it\n";
            return false;
        }
    }
    Commit* prev = nullptr;
    if (r->prevTipId != 0) {
        prev = store.find(r->prevTipId);
        if (prev == nullptr) {
            cerr << "error: cannot undo commit: previous commit not found\n";
            return false;
        }
    }

    int id = c->id;
    b->tip = prev;                     // the branch goes back one step
    store.removeNewest(id);            // delete the commit node
    staging.entries().clear();         // the files are staged again
    copyEntries(r->staged, staging.entries());

    if (!store.save() || !branches.save() || !staging.save()) {
        cerr << "error: cannot write repository data\n";
        return false;
    }
    cout << "Undid commit " << id << " (branch '" << r->branch << "' is back at "
         << (prev != nullptr ? "commit " + to_string(prev->id) : string("no commit"))
         << ", files are staged again)\n";
    return true;
}

static bool undoBranch(UndoRecord* r, BranchList& branches, const HeadInfo& head) {
    if (branches.find(r->branch) == nullptr) {
        cerr << "error: cannot undo: branch '" << r->branch << "' does not exist\n";
        return false;
    }
    if (!head.detached && head.branch == r->branch) {
        cerr << "error: cannot undo: HEAD is on branch '" << r->branch << "'\n";
        return false;
    }
    branches.remove(r->branch);
    if (!branches.save()) {
        cerr << "error: cannot write branches file\n";
        return false;
    }
    cout << "Undid branch '" << r->branch << "'\n";
    return true;
}

static bool undoDelBranch(UndoRecord* r, CommitStore& store, BranchList& branches) {
    if (branches.find(r->branch) != nullptr) {
        cerr << "error: cannot undo: branch '" << r->branch << "' exists again\n";
        return false;
    }
    Commit* tip = nullptr;
    if (r->prevTipId != 0) {
        tip = store.find(r->prevTipId);
        if (tip == nullptr) {
            cerr << "error: cannot undo: commit " << r->prevTipId << " does not exist any more\n";
            return false;
        }
    }
    branches.add(r->branch, tip);
    if (!branches.save()) {
        cerr << "error: cannot write branches file\n";
        return false;
    }
    cout << "Undid branch delete (branch '" << r->branch << "' is back)\n";
    return true;
}

static bool undoCheckout(UndoRecord* r, CommitStore& store, BranchList& branches) {
    HeadInfo old = r->head;
    if (!old.detached && branches.find(old.branch) == nullptr) {
        cerr << "error: cannot undo: branch '" << old.branch << "' does not exist\n";
        return false;
    }
    Commit* c = currentCommit(old, branches, store);
    if (old.detached && c == nullptr) {
        cerr << "error: cannot undo: commit " << old.commitId << " not found\n";
        return false;
    }
    if (c != nullptr && !restoreHistoryFiles(c)) return false;
    Repository::writeHead(old);
    if (old.detached) cout << "Undid checkout (HEAD is at commit " << old.commitId << " again)\n";
    else cout << "Undid checkout (back on branch '" << old.branch << "')\n";
    return true;
}

// minigit undo : reverse the last command that was recorded
int cmdUndo(int, char**) {
    if (!Repository::requireInit()) return 1;

    CommitStore store;
    BranchList branches;
    StagingArea staging;
    UndoStore undo;
    if (!store.load() || !branches.load(store) || !staging.load() || !undo.load()) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    if (undo.empty()) {
        cerr << "nothing to undo\n";
        return 1;
    }

    UndoRecord* r = undo.top();
    HeadInfo head = Repository::readHead();
    bool ok = false;

    if (r->type == "ADD") ok = undoAdd(r, staging);
    else if (r->type == "COMMIT") ok = undoCommit(r, store, branches, staging, head);
    else if (r->type == "BRANCH") ok = undoBranch(r, branches, head);
    else if (r->type == "DELBRANCH") ok = undoDelBranch(r, store, branches);
    else if (r->type == "CHECKOUT") ok = undoCheckout(r, store, branches);
    else cerr << "error: unknown undo record '" << r->type << "'\n";

    if (!ok) return 1;   // the record stays on the stack

    delete undo.pop();
    if (!undo.save()) {
        cerr << "error: cannot write undo history\n";
        return 1;
    }
    return 0;
}
