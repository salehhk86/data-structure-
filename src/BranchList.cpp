#include "BranchList.hpp"
#include "Repository.hpp"
#include <fstream>
#include <sstream>
using namespace std;

BranchList::BranchList() : head_(nullptr), count_(0) {}

BranchList::~BranchList() {
    while (head_ != nullptr) {
        Branch* n = head_;
        head_ = n->next;
        delete n;
    }
}

Branch* BranchList::find(const string& name) const {
    for (Branch* b = head_; b != nullptr; b = b->next)
        if (b->name == name) return b;
    return nullptr;
}

bool BranchList::add(const string& name, Commit* tip) {
    if (find(name) != nullptr) return false;

    Branch* b = new Branch{name, tip, nullptr};
    if (head_ == nullptr) {
        head_ = b;
    } else {
        Branch* last = head_;
        while (last->next != nullptr) last = last->next;
        last->next = b;
    }
    count_++;
    return true;
}

bool BranchList::remove(const string& name) {
    Branch* prev = nullptr;
    for (Branch* b = head_; b != nullptr; prev = b, b = b->next) {
        if (b->name == name) {
            if (prev == nullptr) head_ = b->next;
            else prev->next = b->next;
            delete b;
            count_--;
            return true;
        }
    }
    return false;
}

bool BranchList::save() const {
    ofstream out(Repository::path("branches.txt"));
    if (!out) return false;
    for (Branch* b = head_; b != nullptr; b = b->next)
        out << b->name << " " << (b->tip != nullptr ? b->tip->id : 0) << "\n";
    return true;
}

bool BranchList::load(const CommitStore& store) {
    ifstream in(Repository::path("branches.txt"));
    if (!in) return true;

    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        string name;
        int tipId;
        if (!(ss >> name >> tipId)) return false;

        Commit* tip = nullptr;
        if (tipId != 0) {
            tip = store.find(tipId);
            if (tip == nullptr) return false;
        }
        add(name, tip);
    }
    return true;
}
