#include "IgnoreList.hpp"
#include "Sorting.hpp"
#include <fstream>
using namespace std;

IgnoreList::IgnoreList() : names_(nullptr), count_(0) {}

IgnoreList::~IgnoreList() { delete[] names_; }

// the same file may be written as "./a.txt" or "dir\a.txt"
static string normalize(string s) {
    for (size_t i = 0; i < s.size(); i++)
        if (s[i] == '\\') s[i] = '/';
    while (s.size() >= 2 && s[0] == '.' && s[1] == '/') s = s.substr(2);
    return s;
}

static string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r')) b++;
    while (e > b && (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r')) e--;
    return s.substr(b, e - b);
}

bool IgnoreList::load(const string& path) {
    delete[] names_;
    names_ = nullptr;
    count_ = 0;

    ifstream in(path);
    if (!in) return false;

    // pass 1: count the names, pass 2: fill the array
    string line;
    int total = 0;
    while (getline(in, line)) {
        line = trim(line);
        if (line != "" && line[0] != '#') total++;
    }
    names_ = new string[total > 0 ? total : 1];

    in.clear();
    in.seekg(0);
    while (getline(in, line)) {
        line = trim(line);
        if (line != "" && line[0] != '#') names_[count_++] = normalize(line);
    }

    insertionSortStrings(names_, count_);
    return true;
}

bool IgnoreList::isIgnored(const string& name) const {
    return binarySearchStrings(names_, count_, normalize(name)) >= 0;
}
