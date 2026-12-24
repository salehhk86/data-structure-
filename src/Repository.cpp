#include "Repository.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

string Repository::dirName() { return ".minigit"; }

string Repository::path(const string& name) { return dirName() + "/" + name; }

bool Repository::isInitialized() { return fs::is_directory(dirName()); }

bool Repository::init() {
    if (isInitialized()) return false;

    fs::create_directory(dirName());
    fs::create_directory(path("objects"));   // saved copies of committed files

    ofstream(path("HEAD")) << "branch master\n";
    ofstream(path("branches.txt")) << "master 0\n";
    ofstream(path("staging.txt")) << "MINIGIT-STAGING 1\n0\n";
    ofstream(path("commits.txt")) << "MINIGIT-COMMITS 1\n1\n0\n";
    return true;
}

bool Repository::requireInit() {
    if (isInitialized()) return true;
    cerr << "error: not a minigit repository (run 'minigit init' first)\n";
    return false;
}

HeadInfo Repository::readHead() {
    HeadInfo h;
    ifstream in(path("HEAD"));
    string kind, value;
    if (in >> kind >> value) {
        if (kind == "detached") {
            try {
                h.commitId = stoi(value);
                h.detached = true;
            } catch (...) {
                h = HeadInfo();   // damaged file: fall back to the default branch
            }
        } else {
            h.branch = value;
        }
    }
    return h;
}

void Repository::writeHead(const HeadInfo& h) {
    ofstream out(path("HEAD"));
    if (h.detached) out << "detached " << h.commitId << "\n";
    else out << "branch " << h.branch << "\n";
}
