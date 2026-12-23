#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include "Sorting.hpp"
#include "UndoStore.hpp"
#include <iostream>
using namespace std;

static bool validName(const string& s) {
    if (s == "") return false;
    bool allDigits = true;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == ' ' || s[i] == '\t') return false;
        if (s[i] < '0' || s[i] > '9') allDigits = false;
    }
    return !allDigits;   // a number would look like a commit id
}

// minigit branch          -> list branches in alphabetical order
// minigit branch <name>   -> new branch at the current commit
// minigit branch -d <name> -> delete a branch
int cmdBranch(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;

    CommitStore store;
    BranchList branches;
    if (!store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();

    if (argc == 0) {
        // copy the names into an array and sort them (the saved list is not changed)
        int n = branches.count();
        string* names = new string[n];
        int i = 0;
        for (Branch* b = branches.first(); b != nullptr; b = b->next) names[i++] = b->name;
        insertionSortStrings(names, n);

        for (int k = 0; k < n; k++) {
            bool current = !head.detached && head.branch == names[k];
            cout << (current ? "* " : "  ") << names[k] << "\n";
        }
        delete[] names;
        return 0;
    }

    if (string(argv[0]) == "-d") {
        if (argc < 2) {
            cerr << "usage: minigit branch -d <name>\n";
            return 1;
        }
        string del = argv[1];
        Branch* b = branches.find(del);
        if (b == nullptr) {
            cerr << "error: branch '" << del << "' not found\n";
            return 1;
        }
        if (!head.detached && head.branch == del) {
            cerr << "error: cannot delete the current branch\n";
            return 1;
        }
        int tipId = (b->tip != nullptr) ? b->tip->id : 0;
        branches.remove(del);
        if (!branches.save()) {
            cerr << "error: cannot write branches file\n";
            return 1;
        }
        UndoRecord* rec = new UndoRecord();
        rec->type = "DELBRANCH";
        rec->branch = del;
        rec->prevTipId = tipId;
        recordUndo(rec);
        cout << "Deleted branch '" << del << "'";
        if (tipId != 0) cout << " (it was at commit " << tipId << "; 'minigit gc' removes commits nobody points to)";
        cout << "\n";
        return 0;
    }

    string name = argv[0];
    if (!validName(name)) {
        cerr << "error: invalid branch name (no spaces, not only digits)\n";
        return 1;
    }
    Commit* cur = currentCommit(head, branches, store);
    if (!branches.add(name, cur)) {
        cerr << "error: branch '" << name << "' already exists\n";
        return 1;
    }
    if (!branches.save()) {
        cerr << "error: cannot write branches file\n";
        return 1;
    }
    UndoRecord* rec = new UndoRecord();
    rec->type = "BRANCH";
    rec->branch = name;
    recordUndo(rec);
    cout << "Created branch '" << name << "'\n";
    return 0;
}
