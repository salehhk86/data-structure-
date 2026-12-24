#!/usr/bin/env bash
# Phase 3 test: stack, stash, stash pop, undo. Run from project root after `make`.
set -u
BIN="$(pwd)/minigit"
ROOT="$(mktemp -d)"
pass=0; fail=0
ok()   { pass=$((pass+1)); echo "PASS: $1"; }
bad()  { fail=$((fail+1)); echo "FAIL: $1"; [ -f out.txt ] && cat out.txt; }
check() { local d="$1" e="$2"; shift 2; "$@" >out.txt 2>&1; local rc=$?; [ "$rc" -eq "$e" ] && ok "$d" || bad "$d (rc=$rc, want $e)"; }
contains() { grep -q -- "$2" out.txt && ok "$1" || bad "$1"; }
equals() { local got="${3//$'\r'/}"; [ "$2" = "$got" ] && ok "$1" || { fail=$((fail+1)); echo "FAIL: $1 (got '$got', want '$2')"; }; }
newrepo() { cd "$ROOT"; rm -rf r; mkdir r; cd r; "$BIN" init >/dev/null; }

############ stash ############
newrepo
echo v1 > a.txt
"$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
check "stash with no changes" 0 "$BIN" stash
contains "says no changes" "No local changes"
check "pop on empty stash fails" 1 "$BIN" stash pop

echo v2 > a.txt; echo bnew > b.txt
"$BIN" add a.txt b.txt >/dev/null
check "stash saves state" 0 "$BIN" stash
equals "tracked file back to committed version" "v1" "$(cat a.txt)"
"$BIN" status > out.txt; contains "staging emptied by stash" "Staging area is empty"
"$BIN" stash list > out.txt; contains "stash list has 1 entry" "stash@{0}"
check "stash pop" 0 "$BIN" stash pop
equals "a.txt restored to v2" "v2" "$(cat a.txt)"
"$BIN" status > out.txt
contains "a.txt staged again" "1. a.txt"
contains "b.txt staged again" "2. b.txt"
"$BIN" stash list > out.txt; contains "stash empty after pop" "Stash is empty"
check "second pop fails" 1 "$BIN" stash pop

# LIFO order with two stashes
"$BIN" commit -m c2 >/dev/null
echo v3 > a.txt;  "$BIN" stash >/dev/null
equals "first stash reverts a.txt" "v2" "$(cat a.txt)"
echo v4 > a.txt;  "$BIN" stash >/dev/null
"$BIN" stash list > out.txt
equals "two entries in stack" "2" "$(grep -c 'stash@' out.txt)"
"$BIN" stash pop >/dev/null
equals "pop gives the LAST stash first (v4)" "v4" "$(cat a.txt)"
"$BIN" stash pop >/dev/null
equals "second pop gives the first stash (v3)" "v3" "$(cat a.txt)"
check "bad stash argument" 1 "$BIN" stash nonsense

############ undo ############
newrepo
check "undo with empty history fails" 1 "$BIN" undo
contains "message" "nothing to undo"

echo v1 > a.txt; echo one > b.txt
"$BIN" add a.txt >/dev/null
"$BIN" add b.txt >/dev/null
check "undo add b" 0 "$BIN" undo
"$BIN" status > out.txt
contains "a.txt still staged" "1. a.txt"
equals "b.txt not staged" "0" "$(grep -c 'b.txt' out.txt)"
check "undo add a" 0 "$BIN" undo
"$BIN" status > out.txt; contains "staging empty" "Staging area is empty"

"$BIN" add a.txt b.txt >/dev/null
"$BIN" commit -m first >/dev/null
"$BIN" log > out.txt; contains "commit exists" "commit 1"
check "undo commit" 0 "$BIN" undo
"$BIN" log > out.txt; contains "no commits after undo" "No commits yet"
"$BIN" status > out.txt; contains "files staged again" "1. a.txt"
check "commit again gets id 1" 0 "$BIN" commit -m again
contains "id reused" "\[master 1\]"

echo v2 > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m second >/dev/null
"$BIN" branch feature >/dev/null
check "undo branch" 0 "$BIN" undo
"$BIN" branch > out.txt
equals "feature removed" "0" "$(grep -c feature out.txt)"
check "undo second commit" 0 "$BIN" undo
"$BIN" log > out.txt
equals "one commit left" "1" "$(grep -c '^commit' out.txt)"

"$BIN" branch x >/dev/null
check "checkout x" 0 "$BIN" checkout x
check "undo checkout" 0 "$BIN" undo
"$BIN" status > out.txt; contains "back on master" "On branch master"
check "undo branch x" 0 "$BIN" undo

# undo checkout restores files of the old state
newrepo
echo v1 > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
echo v2 > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout 1 >/dev/null
equals "checkout 1 -> v1" "v1" "$(cat a.txt)"
check "undo checkout 1" 0 "$BIN" undo
equals "file back to v2" "v2" "$(cat a.txt)"
"$BIN" status > out.txt; contains "HEAD on master again" "On branch master"

# undo a commit made on another branch
"$BIN" branch keep >/dev/null
"$BIN" checkout keep >/dev/null
echo v3 > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
check "undo commit on keep" 0 "$BIN" undo
"$BIN" log > out.txt; equals "keep is at c2" "2" "$(grep -c '^commit' out.txt)"

# stash clears the undo history
newrepo
echo v1 > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
echo v2 > a.txt; "$BIN" add a.txt >/dev/null
"$BIN" stash > out.txt; contains "note about undo history" "undo history was cleared"
check "undo after stash has nothing" 1 "$BIN" undo


# stash must also see files that were committed in an OLDER commit
newrepo
echo a1 > a.txt; echo c1 > c.txt
"$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" add c.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
echo a2 > a.txt
check "stash sees a change of a file from an older commit" 0 "$BIN" stash
contains "it was saved" "Saved working state"
equals "a.txt is back to the committed version" "a1" "$(cat a.txt)"
check "stash pop restores the change" 0 "$BIN" stash pop
equals "a.txt has the change again" "a2" "$(cat a.txt)"

echo "passed=$pass failed=$fail"; [ "$fail" -eq 0 ]
