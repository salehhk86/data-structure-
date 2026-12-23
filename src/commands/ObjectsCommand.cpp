#include "Commands.hpp"
#include "ObjectStore.hpp"
#include "Repository.hpp"
#include <filesystem>
#include <iostream>
using namespace std;
namespace fs = std::filesystem;

// minigit objects: shows how every saved file version is stored (to see delta storage working)
int cmdObjects(int, char**) {
    if (!Repository::requireInit()) return 1;

    int count = 0, deltas = 0;
    long long total = 0;
    for (auto& entry : fs::directory_iterator(Repository::path("objects"))) {
        if (!entry.is_regular_file()) continue;
        string name = entry.path().filename().string();
        bool isDelta;
        string base;
        long long size;
        if (!readObjectHeader(name, isDelta, base, size)) {
            cout << name << "  (unreadable)\n";
            continue;
        }
        cout << name << "  " << (isDelta ? "DELTA" : "FULL ") << "  " << size << " bytes";
        if (isDelta) cout << "  (base " << base << ")";
        cout << "\n";
        count++;
        if (isDelta) deltas++;
        total += size;
    }
    cout << count << " object(s), " << deltas << " delta(s), " << total << " bytes on disk\n";
    return 0;
}
