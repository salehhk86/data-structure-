#include "Sorting.hpp"
using namespace std;

static char lower(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A' + 'a';
    return c;
}

bool stringLess(const string& a, const string& b) {
    size_t n = a.size() < b.size() ? a.size() : b.size();
    for (size_t i = 0; i < n; i++) {
        char x = lower(a[i]);
        char y = lower(b[i]);
        if (x != y) return x < y;
    }
    if (a.size() != b.size()) return a.size() < b.size();
    return a < b;   // same letters, different case: keep a fixed order
}

// ---------- 1. Insertion sort ----------
void insertionSortStrings(string* a, int n) {
    for (int i = 1; i < n; i++) {
        string key = a[i];
        int j = i - 1;
        while (j >= 0 && stringLess(key, a[j])) {
            a[j + 1] = a[j];   // shift the bigger element to the right
            j--;
        }
        a[j + 1] = key;
    }
}

// ---------- 2. Merge sort ----------
// true if x must come before y, or they are equal
static bool commitBefore(Commit* x, Commit* y) {
    if (x->timestamp != y->timestamp) return x->timestamp < y->timestamp;
    return x->id <= y->id;
}

// sorts a[lo .. hi-1]; tmp is a helper array of the same size
static void mergeSortRec(Commit** a, Commit** tmp, int lo, int hi) {
    if (hi - lo < 2) return;
    int mid = (lo + hi) / 2;
    mergeSortRec(a, tmp, lo, mid);
    mergeSortRec(a, tmp, mid, hi);

    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (commitBefore(a[i], a[j])) tmp[k++] = a[i++];
        else tmp[k++] = a[j++];
    }
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (k = lo; k < hi; k++) a[k] = tmp[k];
}

void mergeSortCommits(Commit** a, int n) {
    if (n < 2) return;
    Commit** tmp = new Commit*[n];
    mergeSortRec(a, tmp, 0, n);
    delete[] tmp;
}

// ---------- 3. Radix sort ----------
void radixSortBySize(FileEntry* a, int n) {
    if (n < 2) return;

    long long maxSize = 0;
    for (int i = 0; i < n; i++)
        if (a[i].size > maxSize) maxSize = a[i].size;

    FileEntry* out = new FileEntry[n];
    // one counting sort for every decimal digit, from the last digit to the first
    for (long long exp = 1; maxSize / exp > 0; exp *= 10) {
        int count[10] = {0};
        for (int i = 0; i < n; i++)
            count[(a[i].size / exp) % 10]++;
        for (int d = 1; d < 10; d++)
            count[d] += count[d - 1];             // count[d] = end position of digit d
        for (int i = n - 1; i >= 0; i--) {        // going backwards keeps the sort stable
            int d = (int)((a[i].size / exp) % 10);
            out[--count[d]] = a[i];
        }
        for (int i = 0; i < n; i++) a[i] = out[i];
    }
    delete[] out;
}

// ---------- 4. Binary search ----------
int binarySearchStrings(const string* a, int n, const string& key) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (stringLess(key, a[mid])) hi = mid - 1;        // key is in the left half
        else if (stringLess(a[mid], key)) lo = mid + 1;   // key is in the right half
        else return mid;                                  // neither is smaller: equal
    }
    return -1;
}
