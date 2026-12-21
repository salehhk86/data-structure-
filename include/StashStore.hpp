#pragma once
#include "FileEntry.hpp"
#include "Queue.hpp"
#include "Stack.hpp"

// One stash = one saved working state.
struct StashEntry {
    long long timestamp = 0;
    Queue<FileEntry> staged;   // what was in the staging queue
    Queue<FileEntry> saved;    // files whose content was saved (staged + changed tracked files)
};

// A stack of stashes. Saved in .minigit/stash.txt (top of the stack first):
//   MINIGIT-STASH 1
//   <count>
//   stash <timestamp>
//   staged <n>
//   <n lines>
//   saved <m>
//   <m lines>
class StashStore {
    Stack<StashEntry*> stack_;   // pointers, because StashEntry holds queues (not copyable)
public:
    ~StashStore();
    StashStore() {}
    StashStore(const StashStore&) = delete;
    StashStore& operator=(const StashStore&) = delete;

    bool load();
    bool save();

    void push(StashEntry* e) { stack_.push(e); }   // the store now owns e
    StashEntry* pop();                              // caller must delete it (nullptr if empty)
    bool empty() const { return stack_.empty(); }
    int size() const { return stack_.size(); }
    Stack<StashEntry*>& entries() { return stack_; }
};
