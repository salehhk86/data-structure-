#include "ObjectStore.hpp"
#include "Checksum.hpp"
#include "Delta.hpp"
#include "Repository.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
using namespace std;
namespace fs = std::filesystem;

static const int MAX_DEPTH = 10;
static const string MAGIC = "MINIGIT-OBJ ";

static bool readWholeFile(const string& path, string& out) {
    ifstream in(path, ios::binary);
    if (!in) return false;
    ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

static bool writeWholeFile(const string& path, const string& content) {
    ofstream out(path, ios::binary);
    if (!out) return false;
    out.write(content.data(), (streamsize)content.size());
    return static_cast<bool>(out);
}

// header line:  MINIGIT-OBJ FULL    or    MINIGIT-OBJ DELTA <base> <depth>
// bodyPos = where the content / delta text starts
static bool parseObject(const string& data, bool& isDelta, string& base, int& depth, size_t& bodyPos) {
    isDelta = false;
    base = "";
    depth = 0;
    bodyPos = 0;
    if (data.compare(0, MAGIC.size(), MAGIC) != 0) return true;   // old plain copy

    size_t eol = data.find('\n');
    if (eol == string::npos) return false;
    istringstream h(data.substr(MAGIC.size(), eol - MAGIC.size()));
    string kind;
    h >> kind;
    bodyPos = eol + 1;
    if (kind == "FULL") return true;
    if (kind == "DELTA") {
        isDelta = true;
        h >> base >> depth;
        return !h.fail();
    }
    return false;
}

static bool loadObject(const string& checksum, string& content, int& depth, int level) {
    if (level > 50) return false;   // protection against a broken (looping) chain
    string data;
    if (!readWholeFile(Repository::path("objects/" + checksum), data)) return false;

    bool isDelta;
    string base;
    int d;
    size_t pos;
    if (!parseObject(data, isDelta, base, d, pos)) return false;

    if (!isDelta) {
        content = data.substr(pos);
        depth = 0;
        return true;
    }

    string baseContent;
    int baseDepth;
    if (!loadObject(base, baseContent, baseDepth, level + 1)) return false;
    string result;
    if (!applyDelta(baseContent, data.substr(pos), result)) return false;
    if (computeChecksumOfData(result) != checksum) return false;   // check the result
    content = result;
    depth = d;
    return true;
}

bool readObject(const string& checksum, string& content) {
    int depth;
    return loadObject(checksum, content, depth, 0);
}

bool saveObject(const string& filePath, const string& checksum) {
    string dest = Repository::path("objects/" + checksum);
    error_code ec;
    if (fs::exists(dest, ec)) return true;   // already saved
    string content;
    if (!readWholeFile(filePath, content)) return false;
    return writeWholeFile(dest, MAGIC + "FULL\n" + content);
}

bool saveObjectDelta(const string& filePath, const string& checksum, const string& baseChecksum) {
    string dest = Repository::path("objects/" + checksum);
    error_code ec;
    if (fs::exists(dest, ec)) return true;
    if (baseChecksum == "" || baseChecksum == checksum) return saveObject(filePath, checksum);

    string baseContent;
    int baseDepth;
    if (!loadObject(baseChecksum, baseContent, baseDepth, 0) || baseDepth + 1 > MAX_DEPTH)
        return saveObject(filePath, checksum);

    string newContent;
    if (!readWholeFile(filePath, newContent)) return false;

    string body;
    if (!createDelta(baseContent, newContent, body)) return saveObject(filePath, checksum);

    string data = MAGIC + "DELTA " + baseChecksum + " " + to_string(baseDepth + 1) + "\n" + body;
    if (data.size() >= newContent.size() + MAGIC.size() + 5)   // not smaller: keep a full copy
        return saveObject(filePath, checksum);
    return writeWholeFile(dest, data);
}

bool restoreObject(const string& checksum, const string& destPath) {
    string content;
    if (!readObject(checksum, content)) return false;
    error_code ec;
    fs::path p(destPath);
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    return writeWholeFile(destPath, content);
}

bool readObjectHeader(const string& checksum, bool& isDelta, string& base, long long& diskSize) {
    string data;
    if (!readWholeFile(Repository::path("objects/" + checksum), data)) return false;
    diskSize = (long long)data.size();
    int depth;
    size_t pos;
    return parseObject(data, isDelta, base, depth, pos);
}
