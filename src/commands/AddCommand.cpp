#include "Checksum.hpp"
#include "Commands.hpp"
#include "FileEntry.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

int cmdAdd(int argc, char** argv) {
    if (!Repository::requireInit()) return 1;
    if (argc < 1) {
        cerr << "usage: minigit add <filename> [<filename>...]\n";
        return 1;
    }

    StagingArea staging;
    if (!staging.load()) {
        cerr << "error: staging file is corrupted\n";
        return 1;
    }

    int failures = 0;
    for (int i = 0; i < argc; i++) {
        string name = argv[i];

        if (!fs::exists(name)) {
            cerr << "error: '" << name << "' does not exist\n";
            failures++;
            continue;
        }
        if (!fs::is_regular_file(name)) {
            cerr << "error: '" << name << "' is not a regular file\n";
            failures++;
            continue;
        }
        // do not stage the repository's own folder
        if (name.find(".minigit") == 0 || name.find("./.minigit") == 0) {
            cerr << "error: cannot add files inside .minigit\n";
            failures++;
            continue;
        }

        FileEntry e;
        e.name = name;
        e.size = (long long)fs::file_size(name);
        e.checksum = computeChecksum(name);
        if (e.checksum == "") {
            cerr << "error: cannot read '" << name << "'\n";
            failures++;
            continue;
        }

        if (staging.add(e)) cout << "Staged: " << name << " (" << e.size << " bytes)\n";
        else cout << "Updated (already staged): " << name << "\n";
    }

    if (!staging.save()) {
        cerr << "error: cannot write staging file\n";
        return 1;
    }
    return failures > 0 ? 1 : 0;
}
