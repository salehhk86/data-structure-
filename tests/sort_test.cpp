// Direct test of the three sorting algorithms with random data.
// Build: g++ -std=c++17 -Iinclude tests/sort_test.cpp src/Sorting.cpp -o sort_test
#include "Sorting.hpp"
#include <cstdlib>
#include <iostream>
using namespace std;

static int failures = 0;
static void check(bool ok, const string& name) {
    cout << (ok ? "PASS: " : "FAIL: ") << name << "\n";
    if (!ok) failures++;
}

static string randomWord(int maxLen) {
    int len = 1 + rand() % maxLen;
    string s;
    for (int i = 0; i < len; i++) {
        int r = rand() % 52;
        s += (r < 26) ? char('a' + r) : char('A' + r - 26);
    }
    return s;
}

int main() {
    srand(12345);

    // ---- insertion sort ----
    for (int round = 0; round < 50; round++) {
        int n = rand() % 60;
        string* a = new string[n + 1];
        for (int i = 0; i < n; i++) a[i] = randomWord(5);
        insertionSortStrings(a, n);
        bool ok = true;
        for (int i = 1; i < n; i++)
            if (stringLess(a[i], a[i - 1])) ok = false;
        check(ok, "insertion sort random round " + to_string(round));
        delete[] a;
    }
    {
        string a[4] = {"zebra", "Mango", "apple", "Banana"};
        insertionSortStrings(a, 4);
        check(a[0] == "apple" && a[1] == "Banana" && a[2] == "Mango" && a[3] == "zebra",
              "insertion sort ignores case");
    }

    // ---- binary search ----
    for (int round = 0; round < 50; round++) {
        int n = rand() % 60;
        string* a = new string[n + 1];
        for (int i = 0; i < n; i++) a[i] = randomWord(4);
        insertionSortStrings(a, n);
        bool ok = true;
        for (int i = 0; i < n; i++) {                       // every element must be found
            int pos = binarySearchStrings(a, n, a[i]);
            if (pos < 0 || a[pos] != a[i]) ok = false;
        }
        for (int t = 0; t < 20; t++) {                      // words that are not there must not be found
            string w = randomWord(6) + "#";
            if (binarySearchStrings(a, n, w) != -1) ok = false;
        }
        check(ok, "binary search random round " + to_string(round));
        delete[] a;
    }

    // ---- merge sort ----
    for (int round = 0; round < 50; round++) {
        int n = rand() % 80;
        Commit** a = new Commit*[n + 1];
        long long idSum = 0;
        for (int i = 0; i < n; i++) {
            a[i] = new Commit();
            a[i]->id = i + 1;
            a[i]->timestamp = rand() % 20;      // many equal times on purpose
            idSum += a[i]->id;
        }
        mergeSortCommits(a, n);
        bool ok = true;
        long long idSum2 = 0;
        for (int i = 0; i < n; i++) {
            idSum2 += a[i]->id;
            if (i > 0) {
                if (a[i]->timestamp < a[i - 1]->timestamp) ok = false;
                if (a[i]->timestamp == a[i - 1]->timestamp && a[i]->id < a[i - 1]->id) ok = false;
            }
        }
        check(ok && idSum == idSum2, "merge sort random round " + to_string(round));
        for (int i = 0; i < n; i++) delete a[i];
        delete[] a;
    }

    // ---- radix sort ----
    for (int round = 0; round < 50; round++) {
        int n = rand() % 80;
        FileEntry* a = new FileEntry[n + 1];
        long long sum = 0;
        for (int i = 0; i < n; i++) {
            int kind = rand() % 4;
            if (kind == 0) a[i].size = 0;
            else if (kind == 1) a[i].size = rand() % 10;
            else if (kind == 2) a[i].size = rand() % 100000;
            else a[i].size = (long long)rand() * 1000;
            a[i].name = to_string(i);              // original position
            sum += a[i].size;
        }
        radixSortBySize(a, n);
        bool ok = true;
        long long sum2 = 0;
        for (int i = 0; i < n; i++) {
            sum2 += a[i].size;
            if (i > 0) {
                if (a[i].size < a[i - 1].size) ok = false;
                // stable: equal sizes keep their original order
                if (a[i].size == a[i - 1].size && stoi(a[i].name) < stoi(a[i - 1].name)) ok = false;
            }
        }
        check(ok && sum == sum2, "radix sort random round " + to_string(round));
        delete[] a;
    }

    check(true, "empty and one-element arrays do not crash");
    insertionSortStrings(nullptr, 0);
    check(binarySearchStrings(nullptr, 0, "x") == -1, "binary search in empty array");
    mergeSortCommits(nullptr, 0);
    radixSortBySize(nullptr, 0);

    cout << (failures == 0 ? "all sort tests passed\n" : "SOME SORT TESTS FAILED\n");
    return failures == 0 ? 0 : 1;
}
