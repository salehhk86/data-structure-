#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "History.hpp"
#include "ObjectStore.hpp"
#include "Repository.hpp"
#include <iostream>
using namespace std;

static bool isNumber(const string& s) {
    if (s == "") return false;
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

// copy the saved version of every file of the commit into the working folder
static bool restoreCommit(Commit* c) {
    for (auto it = c->files.begin(); it != c->files.end(); ++it) {
        if (!restoreObject(it->checksum, it->name)) {
            cerr << "error: cannot restore '" << it->name << "'\n";
            return false;
        }
    }
    return true;
}

// usage: minigit checkout <commit id>   or   minigit checkout <branch name>
int cmdCheckout(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;
    if (argc < 1) {
        cerr << "usage: minigit checkout <commit id | branch>\n";
        return 1;
    }

    CommitStore store;
    BranchList branches;
    if (!store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();
    string target = argv[0];

    HeadInfo newHead;
    if (isNumber(target)) {
        int id;
        try { id = stoi(target); } catch (...) { id = -1; }
        Commit* c = findReachable(head, branches, store, id);
        if (c == nullptr) {
            cerr << "error: commit " << target << " not found\n";
            return 1;
        }
        if (!restoreCommit(c)) return 1;
        newHead.detached = true;
        newHead.commitId = c->id;
        cout << "HEAD is now at commit " << c->id << ": " << c->message << "\n";
    } else {
        Branch* b = branches.find(target);
        if (b == nullptr) {
            cerr << "error: branch '" << target << "' not found\n";
            return 1;
        }
        if (b->tip != nullptr && !restoreCommit(b->tip)) return 1;
        newHead.detached = false;
        newHead.branch = target;
        cout << "Switched to branch '" << target << "'\n";
    }
    Repository::writeHead(newHead);
    return 0;
}
