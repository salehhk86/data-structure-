#pragma once
#include <string>
#include "Commit.hpp"
#include "CommitStore.hpp"

// A branch is only a name + a pointer to its newest commit (or nullptr).
struct Branch {
    std::string name;
    Commit* tip;
    Branch* next;
};

// Singly linked list of branches. Saved in .minigit/branches.txt as
// one line per branch:  <name> <tipCommitId>   (0 = no commit yet)
class BranchList {
    Branch* head_;
    int count_;
public:
    BranchList();
    ~BranchList();
    BranchList(const BranchList&) = delete;
    BranchList& operator=(const BranchList&) = delete;

    bool add(const std::string& name, Commit* tip);   // false if name exists
    bool remove(const std::string& name);              // false if not found
    Branch* find(const std::string& name) const;
    Branch* first() const { return head_; }
    int count() const { return count_; }

    bool load(const CommitStore& store);
    bool save() const;
};
