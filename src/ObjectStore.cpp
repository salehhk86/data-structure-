#include "ObjectStore.hpp"
#include "Repository.hpp"
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;

bool saveObject(const string& filePath, const string& checksum) {
    string dest = Repository::path("objects/" + checksum);
    error_code ec;
    if (fs::exists(dest, ec)) return true;   // already saved
    fs::copy_file(filePath, dest, ec);
    return !ec;
}

bool restoreObject(const string& checksum, const string& destPath) {
    string src = Repository::path("objects/" + checksum);
    error_code ec;
    fs::path p(destPath);
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    fs::copy_file(src, destPath, fs::copy_options::overwrite_existing, ec);
    return !ec;
}
