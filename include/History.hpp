#pragma once
#include "BranchList.hpp"
#include "CommitStore.hpp"
#include "Repository.hpp"

// The commit HEAD points to (nullptr if there are no commits yet).
Commit* currentCommit(const HeadInfo& head, const BranchList& branches, const CommitStore& store);

// Walk back through the parent pointers from 'start' until the id is found.
Commit* findInHistory(Commit* start, int id);

// Look for the id from the current commit, then from the tip of every branch.
Commit* findReachable(const HeadInfo& head, const BranchList& branches,
                      const CommitStore& store, int id);

// Copy the saved version of every file of the commit into the working folder.
bool restoreCommitFiles(Commit* c);
