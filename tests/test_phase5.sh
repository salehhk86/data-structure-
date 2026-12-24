#!/usr/bin/env bash
# Phase 5 test: .minigitignore, delta storage, merge (DAG + DFS), gc. Run from project root after `make`.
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
newrepo() { cd "$TMP"; rm -rf r; mkdir r; cd r; "$BIN" init >/dev/null; }
ids() { grep '^commit' "$1" | awk '{print $2}' | tr '\n' ' ' | sed 's/ $//'; }

############ unit tests ############
cd "$ROOT"
if g++ -std=c++17 -Iinclude tests/delta_test.cpp src/Delta.cpp -o "$TMP/delta_test" 2>"$TMP/err.txt"; then
  "$TMP/delta_test" > "$TMP/d.txt" 2>&1; rc=$?; tail -1 "$TMP/d.txt"
  [ $rc -eq 0 ] && ok "delta unit tests" || { fail=$((fail+1)); echo "FAIL: delta unit tests"; grep FAIL "$TMP/d.txt" | head; }
else fail=$((fail+1)); echo "FAIL: cannot compile delta_test"; cat "$TMP/err.txt"; fi
if g++ -std=c++17 -Iinclude tests/sort_test.cpp src/Sorting.cpp -o "$TMP/sort_test" 2>"$TMP/err.txt"; then
  "$TMP/sort_test" > "$TMP/s.txt" 2>&1; rc=$?; tail -1 "$TMP/s.txt"
  [ $rc -eq 0 ] && ok "sort + binary search unit tests" || { fail=$((fail+1)); echo "FAIL: sort tests"; grep FAIL "$TMP/s.txt" | head; }
else fail=$((fail+1)); echo "FAIL: cannot compile sort_test"; cat "$TMP/err.txt"; fi

############ .minigitignore ############
newrepo
for i in $(seq 1 25); do echo "file$i.tmp" >> .minigitignore; done
printf '# a comment\n\n  spaced.txt  \n./dot.txt\r\nzzz.log\n' >> .minigitignore
echo x > a.txt; echo x > spaced.txt; echo x > dot.txt; echo x > file13.tmp; echo x > zzz.log; echo x > file99.tmp
check "add with ignored files" 0 "$BIN" add a.txt spaced.txt dot.txt file13.tmp zzz.log file99.tmp
contains "ignored message" "Ignored: file13.tmp"
"$BIN" status > out.txt
contains "a.txt is staged" "a.txt"
contains "file99.tmp is staged (not in the list)" "file99.tmp"
equals "only 2 files staged" "2" "$(grep -c '^  [0-9]' out.txt)"
check "add of ./dot.txt is ignored too" 0 "$BIN" add ./dot.txt
contains "ignored with ./" "Ignored"
newrepo
echo x > a.txt
check "add works without .minigitignore" 0 "$BIN" add a.txt

############ delta storage ############
newrepo
for i in $(seq 1 200); do echo "line number $i of the test file"; done > big.txt
cp big.txt v1.copy
"$BIN" add big.txt >/dev/null; "$BIN" commit -m v1 >/dev/null
sed -i 's/line number 100 /line number 100 CHANGED /' big.txt; cp big.txt v2.copy
"$BIN" add big.txt >/dev/null; "$BIN" commit -m v2 >/dev/null
"$BIN" objects > out.txt
contains "one FULL object" "FULL"
contains "one DELTA object" "DELTA"
contains "summary" "2 object(s), 1 delta(s)"
full=$(grep FULL out.txt | awk '{print $3}'); delta=$(grep DELTA out.txt | awk '{print $3}')
[ "$delta" -lt $((full / 10)) ] && ok "delta ($delta bytes) is much smaller than full ($full bytes)" || bad "delta size ($delta) vs full ($full)"
"$BIN" checkout 1 >/dev/null
cmp -s big.txt v1.copy && ok "checkout 1 restores version 1 exactly" || bad "version 1 differs"
"$BIN" checkout 2 >/dev/null
cmp -s big.txt v2.copy && ok "checkout 2 restores version 2 (read through the delta)" || bad "version 2 differs"

# a long chain (the chain is cut with a full copy every 10 versions)
newrepo
echo "start" > f.txt
for i in $(seq 1 25); do
  echo "change $i" >> f.txt; cp f.txt "ver$i.copy"
  "$BIN" add f.txt >/dev/null; "$BIN" commit -m "c$i" >/dev/null
done
"$BIN" objects > out.txt
full=$(grep -c ' FULL' out.txt)
[ "$full" -ge 2 ] && ok "chain is cut by full copies ($full full objects)" || bad "no full copies inside the chain ($full)"
allok=1
for i in 1 5 10 11 12 20 25; do
  "$BIN" checkout $i >/dev/null
  cmp -s f.txt "ver$i.copy" || { allok=0; echo "version $i differs"; }
done
[ $allok -eq 1 ] && ok "every checked version of the long chain is restored exactly" || bad "chain restore"

# special files: empty, no trailing newline, binary
newrepo
printf 'no newline at the end' > n.txt; : > e.txt; head -c 3000 /dev/urandom > bin.dat
cp n.txt n1.copy; cp e.txt e1.copy; cp bin.dat b1.copy
"$BIN" add n.txt e.txt bin.dat >/dev/null; "$BIN" commit -m s1 >/dev/null
printf 'no newline at the end, but longer' > n.txt; echo "now not empty" > e.txt; head -c 3000 /dev/urandom > bin.dat
cp n.txt n2.copy; cp e.txt e2.copy; cp bin.dat b2.copy
"$BIN" add n.txt e.txt bin.dat >/dev/null; "$BIN" commit -m s2 >/dev/null
"$BIN" checkout 1 >/dev/null
cmp -s n.txt n1.copy && cmp -s e.txt e1.copy && cmp -s bin.dat b1.copy && ok "special files restored (version 1)" || bad "special files v1"
"$BIN" checkout 2 >/dev/null
cmp -s n.txt n2.copy && cmp -s e.txt e2.copy && cmp -s bin.dat b2.copy && ok "special files restored (version 2)" || bad "special files v2"

# objects made by older phases (plain copies) can still be read
newrepo
echo "old style" > o.txt
"$BIN" add o.txt >/dev/null; "$BIN" commit -m old >/dev/null
obj=$(ls .minigit/objects | head -1)
cp o.txt ".minigit/objects/$obj"     # overwrite with a plain copy (no header)
echo changed > o.txt
check "checkout restores a plain old object" 0 "$BIN" checkout 1
equals "content" "old style" "$(cat o.txt)"

############ merge ############
# fast-forward
newrepo
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" branch f >/dev/null; "$BIN" checkout f >/dev/null
echo b > b.txt; "$BIN" add b.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout master >/dev/null; rm -f b.txt
check "merge fast-forward" 0 "$BIN" merge f
contains "says fast-forward" "Fast-forward"
[ -f b.txt ] && ok "b.txt exists after fast-forward" || bad "b.txt missing"
"$BIN" log > out.txt; equals "master has both commits" "2 1" "$(ids out.txt)"
check "merge again is up to date" 0 "$BIN" merge f
contains "up to date" "Already up to date"

# real merge with two parents
newrepo
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" branch f >/dev/null
echo b > b.txt; "$BIN" add b.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout f >/dev/null
echo c > c.txt; "$BIN" add c.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
"$BIN" checkout master >/dev/null
check "merge f into master" 0 "$BIN" merge f
contains "merge commit with parents" "Merge commit 4 (parents 2 and 3)"
equals "c.txt came from f" "c" "$(cat c.txt)"
"$BIN" log > out.txt
equals "log shows the whole DAG in DFS order" "4 2 1 3" "$(ids out.txt)"
contains "merge line in log" "Merge: 2 3"
"$BIN" ls-files > out.txt
contains "ls-files sees all 3 files" "Tracked files (3)"
check "checkout a commit of the other side" 0 "$BIN" checkout 3
check "back to master" 0 "$BIN" checkout master
check "merge is up to date now" 0 "$BIN" merge f
contains "no second merge" "Already up to date"
"$BIN" log --order-date > out.txt; equals "all commits by date" "1 2 3 4" "$(ids out.txt)"

# a later commit on master after the merge, then merge from f again
echo d > d.txt; "$BIN" add d.txt >/dev/null; "$BIN" commit -m c5 >/dev/null
"$BIN" checkout f >/dev/null
echo e > e.txt; "$BIN" add e.txt >/dev/null; "$BIN" commit -m c6 >/dev/null
"$BIN" checkout master >/dev/null
check "second merge uses the merge commit as ancestor" 0 "$BIN" merge f
contains "only e.txt taken" "1 file(s) taken"
"$BIN" log > out.txt; equals "DFS order with two merges" "7 5 4 2 1 3 6" "$(ids out.txt)"

# conflict
newrepo
echo base > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" branch f >/dev/null
echo ours > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout f >/dev/null
echo theirs > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
"$BIN" checkout master >/dev/null
check "merge with conflict fails" 1 "$BIN" merge f
contains "names the file" "a.txt"
equals "file unchanged" "ours" "$(cat a.txt)"
"$BIN" log > out.txt; equals "no merge commit was made" "2 1" "$(ids out.txt)"

# same change on both sides is no conflict
newrepo
echo base > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" branch f >/dev/null
echo same > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout f >/dev/null
echo same > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
echo other > z.txt; "$BIN" add z.txt >/dev/null; "$BIN" commit -m c4 >/dev/null
"$BIN" checkout master >/dev/null
check "identical change merges" 0 "$BIN" merge f
equals "a.txt keeps the shared content" "same" "$(cat a.txt)"

# errors
newrepo
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
check "merge unknown branch" 1 "$BIN" merge nothere
check "merge into itself" 1 "$BIN" merge master
check "merge without argument" 1 "$BIN" merge
"$BIN" branch f >/dev/null
echo b > b.txt; "$BIN" add b.txt >/dev/null
check "merge with staged files is refused" 1 "$BIN" merge f
"$BIN" commit -m c2 >/dev/null
"$BIN" checkout 1 >/dev/null
check "merge on detached HEAD is refused" 1 "$BIN" merge f

############ gc ############
newrepo
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
check "gc with nothing to do" 0 "$BIN" gc
contains "nothing" "Nothing to collect"
"$BIN" branch tmp >/dev/null; "$BIN" checkout tmp >/dev/null
echo unique-content-of-tmp > t.txt; "$BIN" add t.txt >/dev/null; "$BIN" commit -m c2-on-tmp >/dev/null
"$BIN" checkout master >/dev/null
check "cannot delete the current branch" 1 "$BIN" branch -d master
check "cannot delete an unknown branch" 1 "$BIN" branch -d nothere
check "delete branch tmp" 0 "$BIN" branch -d tmp
contains "hint about gc" "gc"
"$BIN" branch > out.txt; equals "tmp is gone" "0" "$(grep -c tmp out.txt)"
check "undo restores the deleted branch" 0 "$BIN" undo
"$BIN" branch > out.txt; equals "tmp is back" "1" "$(grep -c tmp out.txt)"
"$BIN" branch -d tmp >/dev/null
objects_before=$(ls .minigit/objects | wc -l | tr -d ' ')
check "gc removes the orphan commit" 0 "$BIN" gc
contains "one commit and one object" "removed 1 commit(s) and 1 object(s)"
objects_after=$(ls .minigit/objects | wc -l | tr -d ' ')
equals "object files: one less" "$((objects_before - 1))" "$objects_after"
"$BIN" log --order-date > out.txt; equals "only commit 1 is left" "1" "$(ids out.txt)"
check "gc again" 0 "$BIN" gc
contains "nothing left" "Nothing to collect"
echo b > b.txt; "$BIN" add b.txt >/dev/null
check "new commits still work" 0 "$BIN" commit -m c3
contains "ids are not reused after gc" "\[master 3\]"
check "checkout of an old commit still works" 0 "$BIN" checkout 1

# gc keeps the base objects of deltas and the objects of a stash
newrepo
for i in $(seq 1 100); do echo "row $i"; done > d.txt
"$BIN" add d.txt >/dev/null; "$BIN" commit -m v1 >/dev/null
echo extra >> d.txt; cp d.txt v2.copy
"$BIN" add d.txt >/dev/null; "$BIN" commit -m v2 >/dev/null
echo "stashed change" >> d.txt
"$BIN" stash >/dev/null
check "gc keeps everything that is needed" 0 "$BIN" gc
contains "nothing to collect" "Nothing to collect"
"$BIN" checkout 1 >/dev/null; "$BIN" checkout 2 >/dev/null
cmp -s d.txt v2.copy && ok "delta chain still readable after gc" || bad "chain broken by gc"
"$BIN" stash pop >/dev/null
equals "stash content survived gc" "stashed change" "$(tail -1 d.txt)"

# gc after merge keeps everything reachable through the second parent
newrepo
echo a > a.txt; "$BIN" add a.txt >/dev/null; "$BIN" commit -m c1 >/dev/null
"$BIN" branch f >/dev/null
echo b > b.txt; "$BIN" add b.txt >/dev/null; "$BIN" commit -m c2 >/dev/null
"$BIN" checkout f >/dev/null
echo c > c.txt; "$BIN" add c.txt >/dev/null; "$BIN" commit -m c3 >/dev/null
"$BIN" checkout master >/dev/null; "$BIN" merge f >/dev/null
"$BIN" branch -d f >/dev/null
check "gc after merge" 0 "$BIN" gc
contains "nothing removed (commit 3 is reachable through the merge)" "Nothing to collect"
"$BIN" log > out.txt; equals "history intact" "4 2 1 3" "$(ids out.txt)"

echo "passed=$pass failed=$fail"; [ "$fail" -eq 0 ]
