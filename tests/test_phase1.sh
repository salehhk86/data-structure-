#!/usr/bin/env bash
# Phase 1 smoke test. Run from project root after `make`.
set -u
BIN="$(pwd)/minigit"
T="$(mktemp -d)"; cd "$T"
pass=0; fail=0
check() { # desc, expected-exit, cmd...
  local d="$1" e="$2"; shift 2
  "$@" >out.txt 2>&1; local rc=$?
  if [ "$rc" -eq "$e" ]; then pass=$((pass+1)); echo "PASS: $d"
  else fail=$((fail+1)); echo "FAIL: $d (rc=$rc, want $e)"; cat out.txt; fi
}
contains() { grep -q "$2" out.txt && { pass=$((pass+1)); echo "PASS: $1"; } || { fail=$((fail+1)); echo "FAIL: $1"; cat out.txt; }; }

check "add before init is blocked"    1 "$BIN" add a.txt
check "status before init is blocked" 1 "$BIN" status
check "init"                          0 "$BIN" init
check "second init warns"             1 "$BIN" init
contains "warning text" "already initialized"

echo hello > a.txt; echo "world!!" > b.txt; echo "x y" > "c d.txt"
check "add a"        0 "$BIN" add a.txt
check "add missing"  1 "$BIN" add nope.txt
check "add b and 'c d'" 0 "$BIN" add b.txt "c d.txt"
check "status"       0 "$BIN" status
contains "FIFO order a first" "1. a.txt"
contains "3 staged"  "(3,"
check "status is non-destructive" 0 "$BIN" status
contains "still 3 staged" "(3,"

echo changed-content > a.txt
check "re-add updates in place" 0 "$BIN" add a.txt
contains "updated msg" "Updated"
"$BIN" status > out.txt; contains "a.txt keeps position 1" "1. a.txt"
contains "no duplicate" "(3,"
check "cannot add .minigit files" 1 "$BIN" add .minigit/HEAD
check "unknown command fails" 1 "$BIN" frobnicate


# only the folder .minigit is refused, not a file that starts with the same letters
echo x > .minigitignore
check "add .minigitignore is allowed" 0 "$BIN" add .minigitignore
check "add .minigit itself is refused" 1 "$BIN" add .minigit
check "add ./.minigit/HEAD is refused" 1 "$BIN" add ./.minigit/HEAD

echo "passed=$pass failed=$fail"; [ "$fail" -eq 0 ]
