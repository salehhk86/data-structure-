#include "Commands.hpp"
#include "Repository.hpp"
#include <iostream>
using namespace std;

int cmdInit(int, char**) {
    if (Repository::isInitialized()) {
        cerr << "warning: repository already initialized in " << Repository::dirName() << "\n";
        return 1;
    }
    if (!Repository::init()) return 1;
    cout << "Initialized empty minigit repository in " << Repository::dirName()
         << " (default branch: master)\n";
    return 0;
}
