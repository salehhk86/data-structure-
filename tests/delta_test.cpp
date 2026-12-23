// Tests for delta storage: createDelta then applyDelta must give back the new text.
// Build: g++ -std=c++17 -Iinclude tests/delta_test.cpp src/Delta.cpp -o delta_test
#include "Delta.hpp"
#include <cstdlib>
#include <iostream>
using namespace std;

static int failures = 0;
static int total = 0;

static void roundTrip(const string& oldC, const string& newC, const string& name) {
    total++;
    string body, result;
    bool ok = createDelta(oldC, newC, body) && applyDelta(oldC, body, result) && result == newC;
    if (!ok) {
        failures++;
        cout << "FAIL: " << name << "\n";
    }
}

static string randomText(int lines, int alphabet, bool endNL) {
    string s;
    for (int i = 0; i < lines; i++) {
        int len = rand() % 4;                     // many empty and equal lines on purpose
        for (int k = 0; k < len; k++) s += char('a' + rand() % alphabet);
        if (i < lines - 1 || endNL) s += '\n';
    }
    return s;
}

int main() {
    srand(777);

    roundTrip("", "", "both empty");
    roundTrip("", "hello\n", "empty -> text");
    roundTrip("hello\n", "", "text -> empty");
    roundTrip("a\nb\nc\n", "a\nb\nc\n", "same");
    roundTrip("a\nb\nc\n", "a\nX\nc\n", "one line changed");
    roundTrip("a\nb\nc", "a\nb\nc\n", "newline added at the end");
    roundTrip("a\nb\nc\n", "a\nb\nc", "newline removed at the end");
    roundTrip("\n", "\n\n", "only newlines");
    roundTrip("a\r\nb\r\n", "a\r\nc\r\n", "windows line ends");
    roundTrip(string("a\0b\nc\n", 6), string("a\0b\nd\n", 6), "binary zero byte");
    roundTrip("one line", "another line", "no newline at all");

    for (int round = 0; round < 300; round++) {
        string a = randomText(rand() % 40, 3, rand() % 2);
        string b = randomText(rand() % 40, 3, rand() % 2);
        roundTrip(a, b, "random pair " + to_string(round));
        // a small change of a text is the typical case
        string c = a;
        if (!c.empty()) c[rand() % c.size()] = 'z';
        roundTrip(a, c, "random small change " + to_string(round));
    }

    // a delta of a small change must be much smaller than the file
    string big;
    for (int i = 0; i < 500; i++) big += "this is line number " + to_string(i) + "\n";
    string changed = big;
    changed.replace(changed.find("number 250"), 10, "number XXX");
    string body;
    createDelta(big, changed, body);
    total++;
    if (body.size() * 20 > big.size()) { failures++; cout << "FAIL: delta of a small change is too big\n"; }

    // a broken delta must be refused
    total++;
    string result;
    if (applyDelta("a\nb\n", "1 1\n=5\n", result)) { failures++; cout << "FAIL: broken delta accepted\n"; }

    cout << (total - failures) << "/" << total << " delta tests passed\n";
    return failures == 0 ? 0 : 1;
}
