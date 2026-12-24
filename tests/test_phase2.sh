#!/usr/bin/env bash
# Phase 2 test: commit, log, branch, checkout. Run from project root after `make`.
set -u
BIN="$(pwd)/minigit"
T="$(mktemp -d)"; cd "$T"
pass=0; fail=0
ok()   { pass=$((pass+1)); echo "PASS: $1"; }
bad()  { fail=$((fail+1)); echo "FAIL: $1"; [ -f out.txt ] && cat out.txt; }
check() { local d="$1" e="$2"; shift 2; "$@" >out.txt 2>&1; local rc=$?; [ "$rc" -eq "$e" ] && ok "$d" || { bad "$d (rc=$rc, want $e)"; }; }
contains() { grep -q -- "$2" out.txt && ok "$1" || bad "$1"; }
equals() { local got="${3//$'\r'/}"; [ "$2" = "$got" ] && ok "$1" || { fail=$((fail+1)); echo "FAIL: $1 (got '$got', want '$2')"; }; }

check "commit before init is blocked" 1 "$BIN" commit -m x
"$BIN" init >/dev/null
echo v1 > a.txt; echo one > b.txt
"$BIN" add a.txt b.txt >/dev/null

check "commit without -m fails" 1 "$BIN" commit
check "commit 1" 0 "$BIN" commit -m "first commit"
contains "commit prints id 1" "\[master 1\]"
"$BIN" status > out.txt; contains "staging emptied after commit" "Staging area is empty"
check "commit with empty staging fails" 1 "$BIN" commit -m "again"

echo v2 > a.txt
"$BIN" add a.txt >/dev/null
check "commit 2" 0 "$BIN" commit -m "second commit"
"$BIN" log > out.txt
contains "log has commit 2" "commit 2"
contains "log has commit 1" "commit 1"
first=$(grep -m1 '^commit' out.txt)
equals "log shows newest first" "commit 2" "$first"

check "branch feature" 0 "$BIN" branch feature
check "duplicate branch fails" 1 "$BIN" branch feature
check "numeric branch name fails" 1 "$BIN" branch 123
"$BIN" branch > out.txt
contains "list has master (current)" "\* master"
contains "list has feature" "feature"

check "checkout commit 1" 0 "$BIN" checkout 1
equals "a.txt restored to v1" "v1" "$(cat a.txt)"
"$BIN" status > out.txt; contains "status shows detached" "detached at commit 1"
check "commit while detached fails" 1 "$BIN" commit -m "nope"
check "checkout unknown id fails" 1 "$BIN" checkout 99
check "checkout unknown branch fails" 1 "$BIN" checkout nothere

check "checkout master" 0 "$BIN" checkout master
equals "a.txt back to v2" "v2" "$(cat a.txt)"

check "checkout feature" 0 "$BIN" checkout feature
echo v3 > a.txt
"$BIN" add a.txt >/dev/null
check "commit on feature" 0 "$BIN" commit -m "feature work"
contains "feature commit is id 3" "\[feature 3\]"
"$BIN" log > out.txt
contains "feature log has parent chain" "commit 1"
check "checkout master again" 0 "$BIN" checkout master
equals "a.txt is v2 on master" "v2" "$(cat a.txt)"
check "checkout commit of other branch" 0 "$BIN" checkout 3
equals "a.txt is v3 at commit 3" "v3" "$(cat a.txt)"

# data must survive between runs (each command above is a new process)
check "master log still has 2 commits" 0 "$BIN" checkout master
"$BIN" log > out.txt
equals "master has 2 commits" "2" "$(grep -c '^commit' out.txt)"

# file names with spaces
echo sp > "c d.txt"; "$BIN" add "c d.txt" >/dev/null
check "commit file with space" 0 "$BIN" commit -m "space name"
rm "c d.txt"
check "checkout restores deleted file" 0 "$BIN" checkout 4
equals "c d.txt restored" "sp" "$(cat 'c d.txt')"


# checkout restores the WHOLE state of the project at that commit, not only the files of that commit
cd "$T"; rm -rf r2; mkdir r2; cd r2; "$BIN" init >/dev/null
echo a1 > a.txt; echo b1 > b.txt
"$BIN" add a.txt >/dev/null; "$BIN" commit -m only-a >/dev/null
"$BIN" add b.txt >/dev/null; "$BIN" commit -m only-b >/dev/null
rm a.txt b.txt
check "checkout 2 after deleting both files" 0 "$BIN" checkout 2
equals "a.txt (from commit 1) is back" "a1" "$(cat a.txt 2>/dev/null)"
equals "b.txt (from commit 2) is back" "b1" "$(cat b.txt 2>/dev/null)"

# a damaged HEAD file must not crash the program
echo "detached notanumber" > .minigit/HEAD
check "damaged HEAD does not crash" 0 "$BIN" status

echo "passed=$pass failed=$fail"; [ "$fail" -eq 0 ]
