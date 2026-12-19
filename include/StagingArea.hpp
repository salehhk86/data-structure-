#pragma once
#include "FileEntry.hpp"
#include "Queue.hpp"

// Staging area = a queue of FileEntry, saved in .minigit/staging.txt
//   MINIGIT-STAGING 1
//   <count>
//   <size>\t<checksum>\t<name>   (one line per entry, queue order)
class StagingArea {
    Queue<FileEntry> queue_;
public:
    bool load();
    bool save();

    // Returns true if the file was added as new, false if it was already
    // staged (then its data is updated and its place in the queue is kept).
    bool add(const FileEntry& entry);

    Queue<FileEntry>& entries() { return queue_; }
};
