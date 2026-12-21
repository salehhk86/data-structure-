#pragma once
#include <iostream>
#include "FileEntry.hpp"
#include "Queue.hpp"

// copy all entries of one queue to the end of another (the first is not changed)
void copyEntries(Queue<FileEntry>& from, Queue<FileEntry>& to);

// write one line per entry / read n lines into the queue
void writeEntries(std::ostream& out, Queue<FileEntry>& q);
bool readEntries(std::istream& in, Queue<FileEntry>& q, int n);
