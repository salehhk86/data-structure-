#include "Commands.hpp"
#include "Repository.hpp"
#include <iostream>
#include <string>
using namespace std;

static void usage() {
    cerr << "usage: minigit <command> [args]\n"
            "  init                     create repository\n"
            "  add <file>...            stage files\n"
            "  status                   show staging area\n"
            "  commit -m \"message\"      save a version\n"
            "  log [--order-date]       show history (or all commits sorted by date)\n"
            "  branch [name | -d name]  list (sorted) / create / delete branches\n"
            "  checkout <id | branch>   go to a commit or branch\n"
            "  stash [pop | list]       save / restore working state\n"
            "  undo                     reverse the last add/commit/branch/checkout\n"
            "  ls-files [--sort=size]   list tracked files\n"
            "  merge <branch>           merge a branch into the current one\n"
            "  gc                       delete commits and objects nobody needs\n"
            "  objects                  show how the file versions are stored\n";
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 1;
    }
    string cmd = argv[1];
    int n = argc - 2;
    char** args = argv + 2;

    if (cmd == "init") return cmdInit(n, args);
    if (cmd == "add") return cmdAdd(n, args);
    if (cmd == "status") return cmdStatus(n, args);
    if (cmd == "commit") return cmdCommit(n, args);
    if (cmd == "checkout") return cmdCheckout(n, args);
    if (cmd == "branch") return cmdBranch(n, args);
    if (cmd == "log") return cmdLog(n, args);
    if (cmd == "stash") return cmdStash(n, args);
    if (cmd == "undo") return cmdUndo(n, args);
    if (cmd == "ls-files") return cmdLsFiles(n, args);
    if (cmd == "merge") return cmdMerge(n, args);
    if (cmd == "gc") return cmdGc(n, args);
    if (cmd == "objects") return cmdObjects(n, args);

    cerr << "error: unknown command '" << cmd << "'\n";
    usage();
    return 1;
}
