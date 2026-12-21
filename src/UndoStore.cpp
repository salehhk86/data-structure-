#include "UndoStore.hpp"
#include "EntryIO.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace std;

UndoStore::~UndoStore() { clear(); }

void UndoStore::clear() {
    while (!stack_.empty()) delete stack_.pop();
}

UndoRecord* UndoStore::top() {
    return stack_.empty() ? nullptr : stack_.top();
}

UndoRecord* UndoStore::pop() {
    return stack_.empty() ? nullptr : stack_.pop();
}

bool UndoStore::save() {
    ofstream out(Repository::path("undo.txt"));
    if (!out) return false;
    out << "MINIGIT-UNDO 1\n" << stack_.size() << "\n";
    for (auto it = stack_.begin(); it != stack_.end(); ++it) {   // top first
        UndoRecord* r = *it;
        out << "record " << r->type << "\n";
        out << "branch " << r->branch << "\n";
        out << "prevtip " << r->prevTipId << "\n";
        out << "commit " << r->commitId << "\n";
        out << "head " << (r->head.detached ? 1 : 0) << " " << r->head.branch
            << " " << r->head.commitId << "\n";
        out << "staged " << r->staged.size() << "\n";
        writeEntries(out, r->staged);
    }
    return true;
}

// reads one record from the file; false if the format is wrong
static bool readRecord(istream& in, UndoRecord* r) {
    string line, word;

    if (!getline(in, line) || line.size() < 7 || line.substr(0, 7) != "record ") return false;
    r->type = line.substr(7);

    if (!getline(in, line) || line.size() < 7 || line.substr(0, 7) != "branch ") return false;
    r->branch = line.substr(7);

    if (!getline(in, line)) return false;
    istringstream s1(line);
    s1 >> word >> r->prevTipId;
    if (word != "prevtip" || s1.fail()) return false;

    if (!getline(in, line)) return false;
    istringstream s2(line);
    s2 >> word >> r->commitId;
    if (word != "commit" || s2.fail()) return false;

    int detached = 0;
    if (!getline(in, line)) return false;
    istringstream s3(line);
    s3 >> word >> detached >> r->head.branch >> r->head.commitId;
    if (word != "head" || s3.fail()) return false;
    r->head.detached = (detached == 1);

    int n = 0;
    if (!getline(in, line)) return false;
    istringstream s4(line);
    s4 >> word >> n;
    if (word != "staged" || s4.fail()) return false;
    return readEntries(in, r->staged, n);
}

bool UndoStore::load() {
    clear();
    ifstream in(Repository::path("undo.txt"));
    if (!in) return true;

    string line;
    getline(in, line);
    if (line != "MINIGIT-UNDO 1") return false;

    int total;
    try {
        getline(in, line);
        total = stoi(line);
    } catch (...) {
        return false;
    }

    // same trick as the stash: the file lists the top first
    Stack<UndoRecord*> tmp;
    bool ok = true;
    for (int i = 0; i < total && ok; i++) {
        UndoRecord* r = new UndoRecord();
        if (readRecord(in, r)) tmp.push(r);
        else { delete r; ok = false; }
    }
    if (!ok) {
        while (!tmp.empty()) delete tmp.pop();
        return false;
    }
    while (!tmp.empty()) stack_.push(tmp.pop());
    return true;
}

void recordUndo(UndoRecord* r) {
    UndoStore undo;
    if (!undo.load()) {
        cerr << "warning: undo history is corrupted, this command cannot be undone\n";
        delete r;
        return;
    }
    undo.push(r);
    if (!undo.save()) cerr << "warning: cannot save undo history\n";
}
