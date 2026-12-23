#include "BranchList.hpp"
#include "Checksum.hpp"
#include "Commands.hpp"
#include "EntryIO.hpp"
#include "History.hpp"
#include "UndoStore.hpp"
#include "CommitStore.hpp"
#include "ObjectStore.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

// usage: minigit commit -m "message"
int cmdCommit(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;

    // 1. read the message after -m
    string message;
    bool hasM = false;
    for (int i = 0; i < argc; i++) {
        if (string(argv[i]) == "-m") {
            hasM = true;
            for (int j = i + 1; j < argc; j++) {
                if (message != "") message += " ";
                message += argv[j];
            }
            break;
        }
    }
    if (!hasM || message == "") {
        cerr << "usage: minigit commit -m \"message\"\n";
        return 1;
    }
    for (size_t i = 0; i < message.size(); i++)
        if (message[i] == '\n' || message[i] == '\r') message[i] = ' ';

    // 2. checks
    HeadInfo head = Repository::readHead();
    if (head.detached) {
        cerr << "error: HEAD is detached. Use 'minigit checkout <branch>' first.\n";
        return 1;
    }

    StagingArea staging;
    CommitStore store;
    BranchList branches;
    if (!staging.load() || !store.load() || !branches.load(store)) {
        cerr << "error: repository data is corrupted\n";
        return 1;
    }
    if (staging.entries().empty()) {
        cerr << "nothing to commit: staging area is empty\n";
        return 1;
    }
    Branch* branch = branches.find(head.branch);
    if (branch == nullptr) {
        cerr << "error: branch '" << head.branch << "' not found\n";
        return 1;
    }

    // 3. save every staged file (and refresh its data)
    Queue<FileEntry>& q = staging.entries();
    for (auto it = q.begin(); it != q.end(); ++it) {
        if (!fs::is_regular_file(it->name)) {
            cerr << "error: staged file '" << it->name << "' is missing\n";
            return 1;
        }
        string sum = computeChecksum(it->name);
        if (sum != it->checksum)
            cout << "note: '" << it->name << "' changed after add, committing its current content\n";
        it->checksum = sum;
        it->size = (long long)fs::file_size(it->name);

        // delta storage: save only the differences to the previous version of this file
        const FileEntry* prev = findFileVersion(branch->tip, it->name);
        string base = (prev != nullptr) ? prev->checksum : "";
        if (!saveObjectDelta(it->name, sum, base)) {
            cerr << "error: cannot save a copy of '" << it->name << "'\n";
            return 1;
        }
    }

    // 4. undo information, then the new node in the list; the branch now points to it
    UndoRecord* rec = new UndoRecord();
    rec->type = "COMMIT";
    rec->branch = head.branch;
    rec->prevTipId = (branch->tip != nullptr) ? branch->tip->id : 0;
    copyEntries(q, rec->staged);

    Commit* c = store.create(message, q, branch->tip);
    branch->tip = c;
    rec->commitId = c->id;

    if (!store.save() || !branches.save() || !staging.save()) {
        cerr << "error: cannot write repository data\n";
        delete rec;
        return 1;
    }
    recordUndo(rec);
    cout << "[" << head.branch << " " << c->id << "] " << message << "\n";
    cout << c->files.size() << " file(s) committed\n";
    return 0;
}
