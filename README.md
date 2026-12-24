# Git-Mini

A small version-control system written in C++17 for the data structures course.
Every container (queue, stack, linked lists, arrays) and every algorithm (sorting, searching, diff, graph traversal)
is written from scratch: no `std::vector`, `std::list`, `std::queue`, `std::stack` or `std::sort`.

The full project report (architecture, algorithms, code, tests, questions for the defense) is in the Word file
that comes with the project.

## Build and run
    g++ -std=c++17 -Iinclude src/*.cpp src/commands/*.cpp -o minigit     (or: make)
    (on Windows add -static to the g++ line so no dll files are needed; make does it automatically)
    ./minigit init
    ./minigit add file1.txt file2.txt
    ./minigit commit -m "first"

Run the program inside an empty test folder, not inside the source folder.

## Tests (run from the project folder, in Git Bash or a Linux shell)
    bash tests/test_phase1.sh
    bash tests/test_phase2.sh
    bash tests/test_phase3.sh
    bash tests/test_phase4.sh
    bash tests/test_phase5.sh
Each script prints `failed=0` at the end when everything is fine.

## Commands
| Command | What it does |
|---|---|
| `init` | create the repository (`.minigit`) |
| `add <file>...` | put files in the staging queue (names in `.minigitignore` are skipped) |
| `status` | show the branch and the staging queue |
| `commit -m "msg"` | save a version, empty the queue |
| `log` / `log --order-date` | history of the current branch / all commits sorted by date |
| `branch` / `branch <name>` / `branch -d <name>` | list (sorted) / create / delete |
| `checkout <id or branch>` | restore files of a commit or branch |
| `merge <branch>` | merge a branch into the current one |
| `stash` / `stash pop` / `stash list` | temporary save with a stack |
| `undo` | reverse the last add, commit, branch or checkout |
| `ls-files [--sort=size]` | list tracked files, optionally sorted by size |
| `gc` | delete orphan commits and unused objects |
| `objects` | show how file versions are stored (full or delta) |

## Roadmap
| Phase | Scope | Data structures |
|---|---|---|
| 1 (done) | Skeleton, `init`, `add`, `status`, persistence of staging area | Queue + Iterator |
| 2 (done) | `commit`, `log`, `checkout`, `branch`, persistence of commits | Singly linked list, pointers <-> IDs |
| 3 (done) | `stash`, `stash pop`, `stash list`, `undo` | Stack (LIFO) |
| 4 (done) | `branch` (sorted), `log --order-date`, `ls-files --sort=size` | Insertion, Merge, Radix |
| 5 (done) | `.minigitignore` (binary search), delta storage, `merge` (DAG + DFS), `gc`, `branch -d`, `objects` | Binary search, LCS/DP, DAG, DFS with our own Stack |
| 6 (done) | Final report, README, packaging | - |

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

## Phase 3 architecture
- `Stack.hpp` - template linked stack (push/pop/top, O(1)) with an Iterator that walks from top to bottom. Copying is deleted.
- `StashStore` - a `Stack` of stashes. One stash = the staging queue at that time + the content of every staged file and every changed tracked file (copied into `objects/`). Saved in `stash.txt`.
- `UndoStore` - a `Stack` of records, one per command that can be undone (`add`, `commit`, `branch`, `checkout`). Each record keeps what is needed to reverse the command. Saved in `undo.txt`.
- Both stacks are saved top first. When loading, the entries are pushed into a temporary stack and then moved to the real one, which reverses the order back (a small example of using a stack to reverse).
- `stash` -> push, `stash pop` -> pop and apply, `stash list` -> iterate top to bottom, `undo` -> pop one record and reverse it.

### Rules chosen in phase 3
- `stash` saves: the staging queue, the staged files and the tracked files (files of the current commit) that were changed. Then changed tracked files go back to the committed version and the queue is emptied. New staged files stay in the folder.
- `stash` and `stash pop` clear the undo history (they change files in a way undo does not reverse).
- `undo` works for `add`, `commit` (the commit is deleted, its id is reused, files are staged again), `branch` and `checkout` (HEAD and the files go back). If the repository changed so that the undo is not safe, it prints an error and keeps the record.

## Phase 4 architecture
All three algorithms are in `Sorting.cpp` as simple functions on arrays (made with `new[]`, no std containers), so they can be tested alone (`tests/sort_test.cpp`).
- `insertionSortStrings` - Insertion sort, O(n^2). Used by `branch`. The order ignores upper/lower case. The saved branch list is not changed, only a copy of the names is sorted.
- `mergeSortCommits` - Merge sort, O(n log n), with one helper array. Used by `log --order-date`: all commits of the repository (also on other branches), oldest first. Equal times are ordered by id, so the result is always the same.
- `radixSortBySize` - LSD Radix sort, base 10, one counting sort per digit, O(d*(n+10)), stable. Used by `ls-files --sort=size`.
- `ls-files` lists every file name once, with its newest version, found by walking the parent pointers back from the current commit.

## Phase 5 architecture
- `IgnoreList` - reads `.minigitignore` (one file name per line, `#` comments), sorts the names once (insertion sort) and `add` asks `isIgnored()`, which uses `binarySearchStrings` (O(log n)). Names are exact file names; `./` and `\` are normalized.
- `Delta` - line differences between two versions of a file, found with LCS and dynamic programming (O(n*m)); stored as `=k` (keep), `-k` (skip), `+k` (add lines, length-prefixed so any bytes work).
- `ObjectStore` - an object is FULL or DELTA(base). `commit` saves a file as a delta against its previous version (found with `findFileVersion`). Reading follows the chain and checks the checksum of the result. Every 10th version in a row is FULL again, and a delta that is not smaller is stored FULL. Plain objects of older phases can still be read. `minigit objects` shows how objects are stored.
- `Commit` now has `parent2`, so history is a DAG. `Dag.cpp` has the DFS functions (iterative, with our `Stack`, `visited[]` array by commit id): `markAncestors`, `dfsOrder`, `dfsFind`, `findMergeBase`. `log` prints in DFS order, `checkout <id>` searches with DFS.
- Merge base = of all common ancestors the one with the biggest id (ids grow with time, so it has no common descendant).
- `merge <branch>` - already up to date / fast-forward / real merge. A real merge compares every file name between base, ours and theirs: only they changed -> taken into the merge commit; only we changed or same -> nothing to do; both changed differently -> CONFLICT, merge is aborted and nothing is changed. The merge commit has two parents and contains the files taken from the other branch (so the first-parent line always shows the full state).
- `branch -d <name>` deletes a branch (`undo` brings it back). `gc` marks all commits reachable from branches (DFS), deletes the others, then deletes objects that no commit or stash needs (keeping the base objects of deltas).

### Rules chosen in phase 5
- `merge` needs an empty staging area and a branch checked out; there are no conflict markers - a conflict aborts the merge.
- `merge` and `gc` clear the undo history (like `stash`).
- Commit ids are never reused after `gc`.

### Rules chosen in phase 2
- A commit contains exactly the files that were staged (as the project text says).
- `checkout <id>` puts HEAD in "detached" state; committing is blocked until you checkout a branch.
- `checkout` restores the whole state of the project at that commit (the newest version of every file in its history) and does not delete other files.
- Branch names cannot contain spaces or be only digits (a number means a commit id).
