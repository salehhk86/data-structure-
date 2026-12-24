#include "Checksum.hpp"
#include "Commands.hpp"
#include "EntryIO.hpp"
#include "FileEntry.hpp"
#include "IgnoreList.hpp"
#include "Repository.hpp"
#include "StagingArea.hpp"
#include "UndoStore.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

// true for the repository folder itself and everything inside it,
// but not for a file like ".minigitignore" that only starts with the same letters
static bool isInsideRepoFolder(string name) {
    for (size_t i = 0; i < name.size(); i++)
        if (name[i] == '\\') name[i] = '/';
    while (name.size() >= 2 && name[0] == '.' && name[1] == '/') name = name.substr(2);
    return name == ".minigit" || name.find(".minigit/") == 0;
}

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

    // names from .minigitignore (sorted, searched with binary search)
    IgnoreList ignore;
    ignore.load(".minigitignore");

    // undo information: the queue as it was before this command
    UndoRecord* rec = new UndoRecord();
    rec->type = "ADD";
    copyEntries(staging.entries(), rec->staged);

    int failures = 0;
    int changed = 0;
    for (int i = 0; i < argc; i++) {
        string name = argv[i];

        if (ignore.isIgnored(name)) {
            cout << "Ignored: " << name << " (listed in .minigitignore)\n";
            continue;
        }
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
        if (isInsideRepoFolder(name)) {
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
        changed++;
    }

    if (!staging.save()) {
        cerr << "error: cannot write staging file\n";
        delete rec;
        return 1;
    }
    if (changed > 0) recordUndo(rec);
    else delete rec;
    return failures > 0 ? 1 : 0;
}
