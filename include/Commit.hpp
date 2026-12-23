#pragma once
#include <string>
#include "FileEntry.hpp"
#include "Queue.hpp"

// One commit = one node of the history. With merge commits (two parents)
// the history is no longer a list but a DAG (directed graph without cycles).
struct Commit {
    int id = 0;                  // unique id (1, 2, 3, ...)
    std::string message;
    long long timestamp = 0;     // seconds since 1970
    Queue<FileEntry> files;      // files saved in this commit
    int parentId = 0;            // 0 = no parent (used when saving to disk)
    Commit* parent = nullptr;    // pointer to the previous commit
    int parent2Id = 0;           // only a merge commit has a second parent
    Commit* parent2 = nullptr;   // the last commit of the merged branch
    Commit* nextAll = nullptr;   // links ALL commits in one list (bookkeeping)
};
