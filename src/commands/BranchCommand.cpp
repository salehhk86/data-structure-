#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "History.hpp"
#include "Repository.hpp"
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

// minigit branch          -> list branches (sorted list comes in phase 4)
// minigit branch <name>   -> new branch at the current commit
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
        for (Branch* b = branches.first(); b != nullptr; b = b->next) {
            bool current = !head.detached && head.branch == b->name;
            cout << (current ? "* " : "  ") << b->name << "\n";
        }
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
    cout << "Created branch '" << name << "'\n";
    return 0;
}
