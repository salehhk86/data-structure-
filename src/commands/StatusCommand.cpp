#include "Commands.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include <iostream>
using namespace std;

int cmdStatus(int, char**) {
    if (!Repository::requireInit()) return 1;

    StagingArea staging;
    if (!staging.load()) {
        cerr << "error: staging file is corrupted\n";
        return 1;
    }

    HeadInfo head = Repository::readHead();
    if (head.detached) cout << "HEAD detached at commit " << head.commitId << "\n";
    else cout << "On branch " << head.branch << "\n";

    Queue<FileEntry>& q = staging.entries();
    if (q.empty()) {
        cout << "Staging area is empty.\n";
        return 0;
    }

    cout << "Staged files (" << q.size() << ", in FIFO order):\n";
    int number = 1;
    // walk with the iterator: nothing is removed from the queue
    for (auto it = q.begin(); it != q.end(); ++it) {
        cout << "  " << number << ". " << it->name << "  [" << it->size
             << " bytes, " << it->checksum << "]\n";
        number++;
    }
    return 0;
}
