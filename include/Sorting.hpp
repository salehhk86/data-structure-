#pragma once
#include <string>
#include "Commit.hpp"
#include "FileEntry.hpp"

// Alphabetical order, ignoring upper/lower case ("Apple" < "banana").
bool stringLess(const std::string& a, const std::string& b);

// Insertion sort, O(n^2). Used for branch names.
void insertionSortStrings(std::string* a, int n);

// Merge sort, O(n log n). Sorts commits by time (oldest first);
// two commits with the same time are ordered by id.
void mergeSortCommits(Commit** a, int n);

// Radix sort (LSD, base 10, using counting sort for every digit), O(d * (n + 10)).
// Sorts files by size, smallest first. Files with the same size keep their order.
void radixSortBySize(FileEntry* a, int n);

// Binary search in an array sorted with insertionSortStrings, O(log n).
// Returns the position of the key, or -1 if it is not there.
int binarySearchStrings(const std::string* a, int n, const std::string& key);
