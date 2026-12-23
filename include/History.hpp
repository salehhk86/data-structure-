#pragma once
#include <string>
#include "BranchList.hpp"
#include "CommitStore.hpp"
#include "Repository.hpp"

// The commit HEAD points to (nullptr if there are no commits yet).
Commit* currentCommit(const HeadInfo& head, const BranchList& branches, const CommitStore& store);

// Search an id in the ancestors of 'start' (DFS over both parents).
Commit* findInHistory(Commit* start, int id, int maxId);

// Look for the id from the current commit, then from the tip of every branch.
Commit* findReachable(const HeadInfo& head, const BranchList& branches,
                      const CommitStore& store, int id);

// The newest version of a file: walk back along the first parents from
// 'tip' and return the first entry with this name (nullptr if none).
// (A merge commit also contains the files it took from the other branch,
// so the first-parent line always shows the full state.)
const FileEntry* findFileVersion(Commit* tip, const std::string& name);

// Copy the saved version of every file of the commit into the working folder.
bool restoreCommitFiles(Commit* c);

// Copy the newest version of EVERY file of the history of 'tip' into the working folder.
bool restoreHistoryFiles(Commit* tip);
