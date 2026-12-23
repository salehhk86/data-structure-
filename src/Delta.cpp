#include "Delta.hpp"
#include <sstream>
using namespace std;

// Cut a text into lines. endsNL tells if the text ends with a newline.
// The caller must delete[] the array.
static string* splitLines(const string& content, int& n, bool& endsNL) {
    n = 0;
    endsNL = false;
    if (content.empty()) return new string[1];

    int newlines = 0;
    for (size_t i = 0; i < content.size(); i++)
        if (content[i] == '\n') newlines++;
    endsNL = (content[content.size() - 1] == '\n');
    n = newlines + (endsNL ? 0 : 1);

    string* lines = new string[n];
    int idx = 0;
    size_t start = 0;
    for (size_t i = 0; i < content.size(); i++) {
        if (content[i] == '\n') {
            lines[idx++] = content.substr(start, i - start);
            start = i + 1;
        }
    }
    if (!endsNL) lines[idx++] = content.substr(start);
    return lines;
}

bool createDelta(const string& oldContent, const string& newContent, string& body) {
    int n, m;
    bool oldNL, newNL;
    string* a = splitLines(oldContent, n, oldNL);
    string* b = splitLines(newContent, m, newNL);

    if ((long long)(n + 1) * (m + 1) > 4000000) {   // table too big
        delete[] a;
        delete[] b;
        return false;
    }

    // dp[i][j] = length of the longest common part of a[i..] and b[j..]
    int w = m + 1;
    int* dp = new int[(n + 1) * w];
    for (int i = n; i >= 0; i--) {
        for (int j = m; j >= 0; j--) {
            if (i == n || j == m) dp[i * w + j] = 0;
            else if (a[i] == b[j]) dp[i * w + j] = dp[(i + 1) * w + j + 1] + 1;
            else dp[i * w + j] = (dp[(i + 1) * w + j] > dp[i * w + j + 1])
                                     ? dp[(i + 1) * w + j] : dp[i * w + j + 1];
        }
    }

    // Walk through the table and write the operations. Neighbours of the
    // same kind are joined into one run (for example "=5").
    string ops;
    int opCount = 0;
    char runType = 0;
    int runLen = 0;
    string runLines;   // the text of the new lines of a '+' run

    int i = 0, j = 0;
    while (i < n || j < m) {
        char type;
        if (i < n && j < m && a[i] == b[j]) type = '=';
        else if (j >= m) type = '-';
        else if (i >= n) type = '+';
        else if (dp[(i + 1) * w + j] >= dp[i * w + j + 1]) type = '-';
        else type = '+';

        if (runLen > 0 && runType != type) {       // the kind changed: close the run
            ops += runType;
            ops += to_string(runLen) + "\n";
            if (runType == '+') ops += runLines;
            runLines = "";
            runLen = 0;
            opCount++;
        }
        runType = type;
        runLen++;

        if (type == '=') { i++; j++; }
        else if (type == '-') { i++; }
        else {
            runLines += "L " + to_string(b[j].size()) + "\n" + b[j] + "\n";
            j++;
        }
    }
    if (runLen > 0) {
        ops += runType;
        ops += to_string(runLen) + "\n";
        if (runType == '+') ops += runLines;
        opCount++;
    }

    body = string(newNL ? "1" : "0") + " " + to_string(opCount) + "\n" + ops;

    delete[] dp;
    delete[] a;
    delete[] b;
    return true;
}

bool applyDelta(const string& oldContent, const string& body, string& result) {
    int n;
    bool oldNL;
    string* a = splitLines(oldContent, n, oldNL);

    istringstream in(body);
    int newNL = 0, opCount = 0;
    string rest;
    bool ok = static_cast<bool>(in >> newNL >> opCount);
    if (ok) getline(in, rest);   // the end of the header line

    int i = 0;        // position in the old lines
    string out;
    for (int k = 0; k < opCount && ok; k++) {
        string line;
        if (!getline(in, line) || line.size() < 2) { ok = false; break; }
        char type = line[0];
        int cnt = 0;
        try { cnt = stoi(line.substr(1)); } catch (...) { ok = false; break; }

        if (type == '=') {
            if (cnt < 0 || i + cnt > n) { ok = false; break; }
            for (int q = 0; q < cnt; q++) { out += a[i++]; out += '\n'; }
        } else if (type == '-') {
            if (cnt < 0 || i + cnt > n) { ok = false; break; }
            i += cnt;
        } else if (type == '+') {
            for (int q = 0; q < cnt; q++) {
                string head;
                if (!getline(in, head) || head.size() < 3 || head[0] != 'L') { ok = false; break; }
                size_t len = 0;
                try { len = stoul(head.substr(2)); } catch (...) { ok = false; break; }
                string text(len, '\0');
                in.read(&text[0], (streamsize)len);
                if ((size_t)in.gcount() != len) { ok = false; break; }
                in.ignore(1);   // the newline after the text
                out += text;
                out += '\n';
            }
        } else {
            ok = false;
        }
    }
    if (ok && i != n) ok = false;   // every old line must be used or skipped
    delete[] a;
    if (!ok) return false;

    if (newNL == 0 && !out.empty()) out.erase(out.size() - 1);   // no newline at the end
    result = out;
    return true;
}
