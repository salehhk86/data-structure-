#include "Dag.hpp"
#include "Stack.hpp"

// push the second parent first, so the first parent is visited first
static void pushParents(Stack<Commit*>& st, Commit* c) {
    if (c->parent2 != nullptr) st.push(c->parent2);
    if (c->parent != nullptr) st.push(c->parent);
}

void markAncestors(Commit* start, bool* visited) {
    Stack<Commit*> st;
    if (start != nullptr) st.push(start);
    while (!st.empty()) {
        Commit* c = st.pop();
        if (visited[c->id]) continue;
        visited[c->id] = true;
        pushParents(st, c);
    }
}

int dfsOrder(Commit* start, Commit** out, bool* visited) {
    int n = 0;
    Stack<Commit*> st;
    if (start != nullptr) st.push(start);
    while (!st.empty()) {
        Commit* c = st.pop();
        if (visited[c->id]) continue;
        visited[c->id] = true;
        out[n++] = c;
        pushParents(st, c);
    }
    return n;
}

Commit* dfsFind(Commit* start, int id, bool* visited) {
    Stack<Commit*> st;
    if (start != nullptr) st.push(start);
    while (!st.empty()) {
        Commit* c = st.pop();
        if (visited[c->id]) continue;
        visited[c->id] = true;
        if (c->id == id) return c;
        pushParents(st, c);
    }
    return nullptr;
}

Commit* findMergeBase(Commit* a, Commit* b, int maxId) {
    bool* ancestorsOfA = new bool[maxId + 1]();
    markAncestors(a, ancestorsOfA);

    bool* seen = new bool[maxId + 1]();
    Commit* best = nullptr;
    Stack<Commit*> st;
    if (b != nullptr) st.push(b);
    while (!st.empty()) {
        Commit* c = st.pop();
        if (seen[c->id]) continue;
        seen[c->id] = true;
        if (ancestorsOfA[c->id]) {                 // a common ancestor
            if (best == nullptr || c->id > best->id) best = c;
            continue;                              // its ancestors have smaller ids: no need to go on
        }
        pushParents(st, c);
    }
    delete[] ancestorsOfA;
    delete[] seen;
    return best;
}
