#include "Checksum.hpp"
#include <fstream>
using namespace std;

string computeChecksum(const string& path) {
    ifstream in(path, ios::binary);
    if (!in) return "";

    unsigned long long h = 1469598103934665603ULL;   // FNV offset basis
    const unsigned long long prime = 1099511628211ULL;
    char buf[4096];
    while (in) {
        in.read(buf, sizeof(buf));
        streamsize n = in.gcount();
        for (streamsize i = 0; i < n; i++) {
            h ^= (unsigned char)buf[i];
            h *= prime;
        }
    }

    const char* digits = "0123456789abcdef";
    string out(16, '0');
    for (int i = 15; i >= 0; i--) {
        out[i] = digits[h % 16];
        h /= 16;
    }
    return out;
}
