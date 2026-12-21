#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "FileEntry.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include "Sorting.hpp"
#include <iostream>
using namespace std;

// minigit ls-files [--sort=size]
// Lists the files of the repository: for every file name, its newest version
// found while walking back from the current commit.
int cmdLsFiles(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;

    bool sortBySize = false;
    for (int i = 0; i < argc; i++) {
        if (string(argv[i]) == "--sort=size") {
            sortBySize = true;
        } else {
            cerr << "usage: minigit ls-files [--sort=size]\n";
            return 1;
        }
    }

    CommitStore store;
    BranchList branches;
    if (!store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();
    Commit* cur = currentCommit(head, branches, store);
    if (cur == nullptr) {
        cout << "No tracked files (no commits yet).\n";
        return 0;
    }

    // upper bound for the array: all file entries on the way back
    int total = 0;
    for (Commit* c = cur; c != nullptr; c = c->parent) total += c->files.size();

    FileEntry* files = new FileEntry[total];
    int n = 0;
    for (Commit* c = cur; c != nullptr; c = c->parent) {      // newest commit first
        for (auto it = c->files.begin(); it != c->files.end(); ++it) {
            bool seen = false;
            for (int i = 0; i < n; i++)
                if (files[i].name == it->name) seen = true;
            if (!seen) files[n++] = *it;                      // keep the newest version only
        }
    }

    if (sortBySize) radixSortBySize(files, n);

    cout << "Tracked files (" << n << ")" << (sortBySize ? ", smallest first" : "") << ":\n";
    for (int i = 0; i < n; i++)
        cout << files[i].size << "\t" << files[i].name << "\n";
    delete[] files;
    return 0;
}
