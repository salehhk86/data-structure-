#include "Checksum.hpp"
#include <fstream>
using namespace std;

static const unsigned long long FNV_OFFSET = 14695981039346656037ULL;
static const unsigned long long FNV_PRIME = 1099511628211ULL;

static unsigned long long feed(unsigned long long h, const char* data, size_t n) {
    for (size_t i = 0; i < n; i++) {
        h ^= (unsigned char)data[i];
        h *= FNV_PRIME;
    }
    return h;
}

static string toHex(unsigned long long h) {
    const char* digits = "0123456789abcdef";
    string out(16, '0');
    for (int i = 15; i >= 0; i--) {
        out[i] = digits[h % 16];
        h /= 16;
    }
    return out;
}

string computeChecksum(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) return "";

    unsigned long long h = FNV_OFFSET;
    char buf[4096];
    while (in) {
        in.read(buf, sizeof(buf));
        h = feed(h, buf, (size_t)in.gcount());
    }
    return toHex(h);
}

string computeChecksumOfData(const string& data) {
    return toHex(feed(FNV_OFFSET, data.data(), data.size()));
}
