# Git-Mini

A miniature version-control system built on hand-written data structures (C++17).
No `std::vector/list/queue/stack`, no `std::sort` — every container and algorithm is written from scratch.

## Build & run
    make
    ./minigit init
    ./minigit add file1.txt file2.txt
    ./minigit status
    ./tests/test_phase1.sh
    ./tests/test_phase2.sh

## Roadmap
| Phase | Scope | Data structures |
|---|---|---|
| 1 (done) | Skeleton, `init`, `add`, `status`, persistence of staging area | Queue + Iterator |
| 2 (done) | `commit`, `log`, `checkout`, `branch`, persistence of commits | Singly linked list, pointers <-> IDs |
| 3 | `stash`, `stash pop`, `undo` | Stack (LIFO) |
| 4 | `branch`, `log --order-date`, `ls-files --sort=size` | Insertion, Merge/Quick, Counting/Radix |
| 5 | Advanced: `.minigitignore` (binary search), delta storage, `merge` (DAG + DFS), `gc` | Binary search, DAG, graph traversal |
| 6 | Docs, tests, GitHub history, defense prep | - |

## Phase 1 architecture
- `Queue.hpp` - template linked queue (head/tail, O(1) enqueue/dequeue) with an Iterator, so `status` never dequeues. Copying is deleted because the queue owns its nodes.
- `FileEntry` - name, size, checksum (+ helpers to write/read one text line).
- `Checksum` - FNV-1a 64-bit hash of a file.
- `Repository` - `.minigit/` layout, "not initialized" guard, HEAD read/write.
- `StagingArea` - the queue + saving/loading `staging.txt`. Re-adding a file updates it in place and keeps its FIFO position.

## Phase 2 architecture
- `Commit` - one node of the history list: id, message, timestamp, list of files, `parent` pointer.
- `CommitStore` - owns all commit nodes (one extra list through `nextAll`), creates commits (empties the staging queue), saves/loads `commits.txt`. On disk only ids are saved; when loading, parent pointers are rebuilt from ids in a second pass.
- `BranchList` - linked list of branches; each branch is a name + pointer to its newest commit. Saved in `branches.txt`.
- `ObjectStore` - committed files are copied to `.minigit/objects/<checksum>` so `checkout` can restore them.
- `History` - helpers: current commit, and searching by id by walking `parent` pointers from HEAD and from every branch tip.
- Commands: `commit -m`, `log`, `branch [name]`, `checkout <id|branch>`.

### Rules chosen in phase 2
- A commit contains exactly the files that were staged (as the project text says).
- `checkout <id>` puts HEAD in "detached" state; committing is blocked until you checkout a branch.
- `checkout` overwrites working files with the saved versions but does not delete other files.
- Branch names cannot contain spaces or be only digits (a number means a commit id).
