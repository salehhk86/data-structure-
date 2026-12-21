#include "EntryIO.hpp"
#include <string>
using namespace std;

void copyEntries(Queue<FileEntry>& from, Queue<FileEntry>& to) {
    for (auto it = from.begin(); it != from.end(); ++it)
        to.enqueue(*it);
}

void writeEntries(ostream& out, Queue<FileEntry>& q) {
    for (auto it = q.begin(); it != q.end(); ++it)
        out << entryToLine(*it) << "\n";
}

bool readEntries(istream& in, Queue<FileEntry>& q, int n) {
    for (int i = 0; i < n; i++) {
        string line;
        FileEntry e;
        if (!getline(in, line) || !lineToEntry(line, e)) return false;
        q.enqueue(e);
    }
    return true;
}
