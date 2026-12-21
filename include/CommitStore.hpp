#pragma once
#include <string>
#include "Commit.hpp"

// Owns every commit node. Saved in .minigit/commits.txt:
//   MINIGIT-COMMITS 1
//   <nextId>
//   <count>
//   then for each commit:
//   commit <id> <parentId> <timestamp>
//   message <text>
//   files <n>
//   <n lines: size\tchecksum\tname>
// Memory addresses are NOT saved. We save parent ids, and when loading
// we find each parent by its id and set the pointer again.
class CommitStore {
    Commit* head_;   // first node of the "all commits" list
    int nextId_;
    int count_;
    void clear();
public:
    CommitStore();
    ~CommitStore();
    CommitStore(const CommitStore&) = delete;
    CommitStore& operator=(const CommitStore&) = delete;

    bool load();
    bool save() const;

    // Makes a new commit. All files are taken OUT of the staged queue.
    Commit* create(const std::string& message, Queue<FileEntry>& staged, Commit* parent);

    // Used by undo: delete the newest commit (only if it has this id).
    bool removeNewest(int id);

    Commit* find(int id) const;   // search in the "all commits" list
    Commit* first() const { return head_; }   // newest commit created; follow nextAll for the rest
    int count() const { return count_; }
};
