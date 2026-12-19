#include "BranchList.hpp"
#include "Commands.hpp"
#include "CommitStore.hpp"
#include "History.hpp"
#include "Repository.hpp"
#include <ctime>
#include <iostream>
using namespace std;

// minigit log: walk the parent pointers from the current commit back to the first one
int cmdLog(int, char**) {
    if (!Repository::requireInit()) return 1;

    CommitStore store;
    BranchList branches;
    if (!store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    HeadInfo head = Repository::readHead();

    Commit* c = currentCommit(head, branches, store);
    if (c == nullptr) {
        cout << "No commits yet.\n";
        return 0;
    }
    while (c != nullptr) {
        time_t t = (time_t)c->timestamp;
        char buf[32];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&t));
        cout << "commit " << c->id << "\n";
        cout << "Date:  " << buf << "\n";
        cout << "Files: " << c->files.size() << "\n";
        cout << "    " << c->message << "\n\n";
        c = c->parent;
    }
    return 0;
}
