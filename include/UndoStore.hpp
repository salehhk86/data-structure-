#pragma once
#include <string>
#include "FileEntry.hpp"
#include "Queue.hpp"
#include "Repository.hpp"
#include "Stack.hpp"

// One record = enough information to reverse one command.
//   ADD      : staged  = the staging queue BEFORE the add
//   COMMIT   : branch, prevTipId (tip before), commitId (the new commit),
//              staged  = the files that were committed
//   BRANCH   : branch  = name of the new branch
//   CHECKOUT : head    = HEAD BEFORE the checkout
struct UndoRecord {
    std::string type;
    std::string branch;
    int prevTipId = 0;
    int commitId = 0;
    HeadInfo head;
    Queue<FileEntry> staged;
};

// Stack of records. Saved in .minigit/undo.txt (top first):
//   MINIGIT-UNDO 1
//   <count>
//   record <type>
//   branch <name>
//   prevtip <id>
//   commit <id>
//   head <detached 0/1> <branch> <commitId>
//   staged <n>
//   <n lines>
class UndoStore {
    Stack<UndoRecord*> stack_;
public:
    UndoStore() {}
    ~UndoStore();
    UndoStore(const UndoStore&) = delete;
    UndoStore& operator=(const UndoStore&) = delete;

    bool load();
    bool save();

    void push(UndoRecord* r) { stack_.push(r); }   // the store now owns r
    UndoRecord* top();                              // nullptr if empty
    UndoRecord* pop();                              // caller must delete it
    void clear();
    bool empty() const { return stack_.empty(); }
    int size() const { return stack_.size(); }
};

// Load the undo stack, push the record, save. Takes ownership of r.
void recordUndo(UndoRecord* r);
