#include "BranchList.hpp"
#include "Commands.hpp"
#include "Dag.hpp"
#include "CommitStore.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include "Sorting.hpp"
#include <ctime>
#include <iostream>
using namespace std;

static void printCommit(Commit* c) {
    time_t t = (time_t)c->timestamp;
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
    cout << "commit " << c->id << "\n";
    if (c->parent2 != nullptr) cout << "Merge: " << c->parentId << " " << c->parent2Id << "\n";
    cout << "Date:  " << buf << "\n";
    cout << "Files: " << c->files.size() << "\n";
    cout << "    " << c->message << "\n\n";
}

// minigit log: all ancestors of the current commit, in DFS order.
// (In a history without merges this is simply the parent pointers back to the first commit.)
static int logHistory(const CommitStore& store, const BranchList& branches) {
    HeadInfo head = Repository::readHead();
    Commit* c = currentCommit(head, branches, store);
    if (c == nullptr) {
        cout << "No commits yet.\n";
        return 0;
    }
    bool* visited = new bool[store.maxId() + 1]();
    Commit** order = new Commit*[store.count()];
    int n = dfsOrder(c, order, visited);
    for (int i = 0; i < n; i++) printCommit(order[i]);
    delete[] order;
    delete[] visited;
    return 0;
}

// minigit log --order-date: ALL commits of the repository, oldest first (merge sort)
static int logByDate(const CommitStore& store) {
    int n = store.count();
    if (n == 0) {
        cout << "No commits yet.\n";
        return 0;
    }
    Commit** all = new Commit*[n];
    int i = 0;
    for (Commit* c = store.first(); c != nullptr; c = c->nextAll) all[i++] = c;

    mergeSortCommits(all, n);

    for (int k = 0; k < n; k++) printCommit(all[k]);
    delete[] all;
    return 0;
}

int cmdLog(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;

    CommitStore store;
    BranchList branches;
    if (!store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }

    if (argc == 0) return logHistory(store, branches);
    if (string(argv[0]) == "--order-date") return logByDate(store);
    cerr << "usage: minigit log [--order-date]\n";
    return 1;
}
