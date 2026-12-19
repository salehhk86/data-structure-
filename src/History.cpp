#include "History.hpp"

Commit* currentCommit(const HeadInfo& head, const BranchList& branches, const CommitStore& store) {
    if (head.detached) return store.find(head.commitId);
    Branch* b = branches.find(head.branch);
    return (b != nullptr) ? b->tip : nullptr;
}

Commit* findInHistory(Commit* start, int id) {
    Commit* c = start;
    while (c != nullptr) {
        if (c->id == id) return c;
        c = c->parent;
    }
    return nullptr;
}

Commit* findReachable(const HeadInfo& head, const BranchList& branches,
                      const CommitStore& store, int id) {
    Commit* found = findInHistory(currentCommit(head, branches, store), id);
    if (found != nullptr) return found;

    for (Branch* b = branches.first(); b != nullptr; b = b->next) {
        found = findInHistory(b->tip, id);
        if (found != nullptr) return found;
    }
    return nullptr;
}
