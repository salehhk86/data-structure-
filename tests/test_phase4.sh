#!/usr/bin/env bash
# Phase 4 test: sorting. Run from project root after `make`.
set -u
BIN="$(pwd)/minigit"
ROOT="$(pwd)"
TMP="$(mktemp -d)"
pass=0; fail=0
ok()   { pass=$((pass+1)); echo "PASS: $1"; }
bad()  { fail=$((fail+1)); echo "FAIL: $1"; [ -f out.txt ] && cat out.txt; }
check() { local d="$1" e="$2"; shift 2; "$@" >out.txt 2>&1; local rc=$?; [ "$rc" -eq "$e" ] && ok "$d" || bad "$d (rc=$rc, want $e)"; }
contains() { grep -q -- "$2" out.txt && ok "$1" || bad "$1"; }
equals() { local got="${3//$'\r'/}"; [ "$2" = "$got" ] && ok "$1" || { fail=$((fail+1)); echo "FAIL: $1 (got '$got', want '$2')"; }; }

# ---- the three algorithms alone, with random data ----
cd "$ROOT"
if g++ -std=c++17 -Iinclude tests/sort_test.cpp src/Sorting.cpp -o "$TMP/sort_test" 2>"$TMP/err.txt"; then
  "$TMP/sort_test" > "$TMP/sort_out.txt" 2>&1; rc=$?
  tail -1 "$TMP/sort_out.txt"
  if [ $rc -eq 0 ]; then ok "sort algorithms (random tests)"; else fail=$((fail+1)); echo "FAIL: sort algorithms"; grep FAIL "$TMP/sort_out.txt" | head; fi
else
  fail=$((fail+1)); echo "FAIL: cannot compile sort_test"; cat "$TMP/err.txt"
fi

# ---- branch: alphabetical ----
cd "$TMP"; rm -rf r; mkdir r; cd r
"$BIN" init >/dev/null
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
for b in zebra apple Mango banana; do "$BIN" branch $b >/dev/null; done
"$BIN" branch > out.txt
equals "branches sorted alphabetically" "apple banana Mango master zebra" "$(sed 's/^[ *]*//' out.txt | tr '\n' ' ' | sed 's/ $//')"
contains "current branch is marked" "\* master"
"$BIN" checkout zebra >/dev/null
"$BIN" branch > out.txt
contains "marker follows checkout" "\* zebra"
"$BIN" checkout master >/dev/null

# ---- log --order-date ----
echo b > b.txt; "$BIN" add b.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout apple >/dev/null
echo c > c.txt; "$BIN" add c.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
"$BIN" checkout master >/dev/null
echo d > d.txt; "$BIN" add d.txt >/dev/null; "$BIN" commit -m c4 >/dev/null
"$BIN" log --order-date > out.txt
equals "all commits (also other branches) oldest first" "1 2 3 4" "$(grep '^commit' out.txt | awk '{print $2}' | tr '\n' ' ' | sed 's/ $//')"
"$BIN" log > out.txt
equals "plain log only follows current branch" "4 2 1" "$(grep '^commit' out.txt | awk '{print $2}' | tr '\n' ' ' | sed 's/ $//')"
check "bad log argument" 1 "$BIN" log --nonsense

# ---- ls-files --sort=size ----
cd "$TMP"; rm -rf r2; mkdir r2; cd r2
"$BIN" init >/dev/null
check "ls-files with no commits" 0 "$BIN" ls-files
contains "message" "No tracked files"
head -c 100 /dev/zero | tr '\0' 'x' > big.txt
head -c 5   /dev/zero | tr '\0' 'x' > small.txt
head -c 50  /dev/zero | tr '\0' 'x' > mid.txt
"$BIN" add big.txt small.txt >/dev/null; "$BIN" commit -m first >/dev/null
"$BIN" add mid.txt >/dev/null; "$BIN" commit -m second >/dev/null
check "ls-files --sort=size" 0 "$BIN" ls-files --sort=size
equals "sorted by size, smallest first" "small.txt mid.txt big.txt" "$(tail -n +2 out.txt | cut -f2 | tr '\n' ' ' | sed 's/ $//')"
contains "sizes printed" "100"
# a newer version of a file replaces the older one
head -c 500 /dev/zero | tr '\0' 'x' > small.txt
"$BIN" add small.txt >/dev/null; "$BIN" commit -m third >/dev/null
"$BIN" ls-files --sort=size > out.txt
equals "newest version is used (small.txt is now biggest)" "mid.txt big.txt small.txt" "$(tail -n +2 out.txt | cut -f2 | tr '\n' ' ' | sed 's/ $//')"
equals "no duplicate names" "3" "$(tail -n +2 out.txt | wc -l | tr -d ' ')"
"$BIN" ls-files > out.txt
contains "ls-files without sort works" "Tracked files (3)"
check "bad ls-files option" 1 "$BIN" ls-files --sort=name

echo "passed=$pass failed=$fail"; [ "$fail" -eq 0 ]
