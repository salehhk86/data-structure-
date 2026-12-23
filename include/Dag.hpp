#pragma once
#include "Commit.hpp"

// With merge commits the history is a DAG. These functions walk it with
// DFS (depth-first search) using our own Stack. A commit that can be reached
// by two paths is visited only once (visited[] is indexed by commit id,
// so it needs maxId + 1 entries, all false at the start).

// Mark the commit itself and all its ancestors.
void markAncestors(Commit* start, bool* visited);

// Write the commits in DFS order (first parent before second parent) into
// out[]; returns how many were written.
int dfsOrder(Commit* start, Commit** out, bool* visited);

// DFS search for a commit id; nullptr if it is not an ancestor of start.
Commit* dfsFind(Commit* start, int id, bool* visited);

// The best common ancestor of two commits: of all common ancestors the one
// with the biggest id (ids grow with time, so it has no common descendant).
// nullptr if there is none.
Commit* findMergeBase(Commit* a, Commit* b, int maxId);
