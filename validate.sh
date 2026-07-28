#!/usr/bin/env bash
# validate.sh -- reproduces every correctness check behind the pass-9 change,
# plus the two coverage gaps found during review (the t=64 cycle path, and the
# absence of any positive control). Run this on the M4 before trusting anything.
# ~6 min through k=12.
#
#   bash validate.sh [path/to/eg6x.cpp]
set -uo pipefail
SRC="${1:-eg6x.cpp}"
CXX="${CXX:-g++}"
FLAGS="-O3 -flto -march=native"
FAIL=0
ok(){ printf "  \033[32mPASS\033[0m %s\n" "$1"; }
bad(){ printf "  \033[31mFAIL\033[0m %s\n" "$1"; FAIL=1; }

echo "== building =="
$CXX $FLAGS -o /tmp/egx "$SRC"           || { echo "build failed"; exit 1; }
$CXX $FLAGS -DVERIFY -o /tmp/egxv "$SRC" || { echo "verify build failed"; exit 1; }
echo "  ok"

echo
echo "== 1. serial counts vs the project's reference values =="
for e in "9:EXPLORES=511 SUBSETS=1930 MAXN=20" \
         "10:EXPLORES=3007 SUBSETS=10422 MAXN=27" \
         "11:EXPLORES=22338 SUBSETS=69453 MAXN=35" \
         "12:EXPLORES=228536 SUBSETS=615003 MAXN=44"; do
  k="${e%%:*}"; want="${e#*:}"
  got=$(/tmp/egx "$k" 2>&1 >/dev/null | head -1)
  [ "$got" = "$want" ] && ok "k=$k  $got" || bad "k=$k  got [$got] want [$want]"
done

echo
echo "== 2. cross-check against the ORIGINAL AUTHORS' implementation =="
echo "   (github.com/rbsandeep/Erdos-Gyarfas -- shares no code with ours)"
[ -d /tmp/egref ] || git clone -q --depth 1 https://github.com/rbsandeep/Erdos-Gyarfas.git /tmp/egref 2>/dev/null
if [ -d /tmp/egref ]; then
  python3 - << 'PY'
import pathlib
p = pathlib.Path('/tmp/egref/src/lib.cpp'); s = p.read_text()
if 'REF_EXPLORES' not in s:
    s = '#include <cstdio>\n' + s
    s = s.replace('#include "graph.h"', '#include "graph.h"\n\nlong long REF_EXPLORES=0, REF_SUBSETS=0; int REF_MAXN=0;')
    s = s.replace('void explore(Graph* graph, int anchor_node) {',
                  'void explore(Graph* graph, int anchor_node) {\n    REF_EXPLORES++;')
    s = s.replace('    while (success) {\n        if (graph->is_ind_pk_free()) {',
                  '    while (success) {\n        REF_SUBSETS++; if (graph->n > REF_MAXN) REF_MAXN = graph->n;\n        if (graph->is_ind_pk_free()) {')
    s = s.replace('    explore(g, k-2);',
                  '    explore(g, k-2);\n    fprintf(stderr, "EXPLORES=%lld SUBSETS=%lld MAXN=%d\\n", REF_EXPLORES, REF_SUBSETS, REF_MAXN);', 1)
    p.write_text(s)
PY
  ( cd /tmp/egref && make clean >/dev/null 2>&1; make >/dev/null 2>&1 )
  for k in 3 4 5 6 7 8 9 10 11; do
    a=$(/tmp/egref/out/a.out "$k" 2>&1 >/dev/null | head -1)
    b=$(/tmp/egx "$k" 2>&1 >/dev/null | head -1)
    [ "$a" = "$b" ] && ok "k=$k  $b" || bad "k=$k  authors [$a] vs ours [$b]"
  done
else
  echo "  (skipped -- no network)"
fi

echo
echo "== 3. -DVERIFY: hasPkContaining(u) vs the old fullHasPk(), every call =="
for k in 9 10 11 12; do
  n=$(/tmp/egxv "$k" 2>&1 >/dev/null | grep -c "VERIFY FAIL")
  [ "$n" = "0" ] && ok "k=$k  0 disagreements" || bad "k=$k  $n disagreements"
done

echo
echo "== 4. shard sums reproduce serial counts exactly =="
python3 - << 'PY'
import subprocess, re, sys
def run(k, args):
    r = subprocess.run(['/tmp/egx', str(k)] + [str(a) for a in args], capture_output=True, text=True)
    m = re.search(r'EXPLORES=(\d+) SUBSETS=(\d+) MAXN=(\d+)', r.stderr)
    return tuple(int(x) for x in m.groups())
bad = 0
for k in (10, 11):
    ser = run(k, [])
    cases = [(d, nt, [(t, t+1) for t in range(nt)]) for d in (2,4,6,8,10) for nt in (3,8,17)]
    cases.append((6, 17, [(0,4),(4,9),(9,17)]))     # chunked ranges
    cases.append((8, 50, [(0,1),(1,50)]))
    for d, nt, chunks in cases:
        tot = [0,0,0]
        for lo, hi in chunks:
            e,s,n = run(k, [d, lo, nt, hi]); tot[0]+=e; tot[1]+=s; tot[2]=max(tot[2],n)
        if tuple(tot) != ser:
            print(f"  \033[31mFAIL\033[0m k={k} depth={d} ntasks={nt} -> {tuple(tot)} want {ser}"); bad = 1
    print(f"  \033[32mPASS\033[0m k={k}  {len(cases)} shard configurations all sum to {ser}")
sys.exit(bad)
PY
[ $? -ne 0 ] && FAIL=1

echo
echo "== 5. search tree unchanged at k=14/15 scale (branch-point counts) =="
echo "   expected: k=14 d8/d10/d12 = 22802 / 57871 / 95148"
echo "             k=15 d8/d10/d12 = 34816 / 101616 / 206208   (NO Markstrom prune)"
sed 's|fprintf(stderr, "EXPLORES=%llu SUBSETS=%llu MAXN=%d\\n", EXPLORES, NODES, MAXN_SEEN);|fprintf(stderr, "BRANCHPOINTS=%llu\\n", PREFIX);|' "$SRC" > /tmp/egbp.cpp
$CXX -O3 -march=native -o /tmp/egbp /tmp/egbp.cpp
for spec in "14 8 22802" "14 10 57871" "14 12 95148" "15 8 34816" "15 10 101616" "15 12 206208"; do
  set -- $spec
  got=$(/tmp/egbp "$1" "$2" 999999999 1000000000 2>&1 >/dev/null | grep -o 'BRANCHPOINTS=[0-9]*' | cut -d= -f2)
  [ "$got" = "$3" ] && ok "k=$1 depth=$2  $got" || bad "k=$1 depth=$2  got $got want $3"
done

echo
echo "== 6. badEdge() vs brute force, incl. the t=64 path that k<=13 CANNOT reach =="
if [ -f test_badedge.cpp ]; then
  $CXX -O2 -o /tmp/tbe test_badedge.cpp 2>/dev/null
  if /tmp/tbe > /tmp/tbe.log 2>&1; then
    ok "$(grep -o 'ALL PASSED.*' /tmp/tbe.log)"
    grep -E 'C_64 closing|C_64 \+ tail of 1 |C_65 \(N=65|bridge between|random graphs' /tmp/tbe.log | sed 's/^  pass/    /'
  else
    bad "test_badedge reported failures:"; grep FAIL /tmp/tbe.log | head -5
  fi
else
  echo "  (skipped -- test_badedge.cpp not present)"
fi

echo
echo "== 7. POSITIVE CONTROL: can the search find a counterexample at all? =="
echo "   Every rung of the ladder is a NEGATIVE result. That is only meaningful if"
echo "   the search can produce a POSITIVE when one provably exists."
$CXX -O3 -march=native -DPOSCTRL_MAX=4 -o /tmp/egpc4 "$SRC"
out=$(timeout 120 /tmp/egpc4 6 2>/dev/null); rc=$?
if [ "$rc" = "100" ]; then
  n=$(echo "$out" | head -1 | grep -o '[0-9]*')
  deg=$(echo "$out" | tail -n +2 | awk -F: '{print NF-1+gsub(/ /," ")}' | sort -u | tr '\n' ' ')
  if [ "$n" = "10" ]; then
    ok "forbid only C4, k=6 -> counterexample on 10 vertices"
    echo "       3-regular, girth 5, 10 vertices == the Petersen graph (unique (3,5)-cage)"
  else
    bad "forbid only C4, k=6 -> expected 10 vertices, got $n"
  fi
else
  bad "forbid only C4, k=6 -> search found NOTHING (rc=$rc). The search cannot"
  echo "       produce a positive; every negative result is therefore worthless."
fi
$CXX -O3 -march=native -DPOSCTRL_MAX=8 -o /tmp/egpc8 "$SRC"
timeout 120 /tmp/egpc8 11 >/dev/null 2>&1; rc=$?
[ "$rc" = "0" ] && ok "forbid C4+C8, k=11 -> True (consistent: smallest cubic {4,8}-free graph has 24 vertices, Markstrom 2004)" \
                || bad "forbid C4+C8, k=11 -> rc=$rc, expected 0"

echo
echo "== 8. CUBIC ladder cross-checked against the authors' code (degree-capped) =="
if [ -f eg_cubic.cpp ] && [ -d /tmp/egref ]; then
  $CXX -O3 -march=native -DMAXDEG=3 -o /tmp/egcub eg_cubic.cpp 2>/dev/null
  python3 - << 'PY'
import pathlib
p = pathlib.Path('/tmp/egref/src/graph.cpp'); s = p.read_text()
old = """    while (get_next_neighbors(cur_safe_neighbors)) {
        add_edges(cur_safe_neighbors);
        if (!has_forbidden_cycle()) {"""
new = """    while (get_next_neighbors(cur_safe_neighbors)) {
        add_edges(cur_safe_neighbors);
        bool degok = true;
#ifdef REF_MAXDEG
        for (int i = 0; i < n; i++) if (get_degree(i) > REF_MAXDEG) { degok = false; break; }
#endif
        if (degok && !has_forbidden_cycle()) {"""
if old in s: p.write_text(s.replace(old, new, 1))
PY
  ( cd /tmp/egref && make clean >/dev/null 2>&1; make CXXFLAGS="-Iinclude -std=c++17 -O3 -DREF_MAXDEG=3" >/dev/null 2>&1 )
  for k in 3 5 7 9 11 12 13 14; do
    a=$(/tmp/egref/out/a.out "$k" 2>&1 >/dev/null | sed 's/REF //')
    b=$(/tmp/egcub "$k" 2>&1 >/dev/null | head -1)
    [ "$a" = "$b" ] && ok "k=$k  $b" || bad "k=$k  authors [$a] vs ours [$b]"
  done
else
  echo "  (skipped -- needs eg_cubic.cpp and the cloned reference)"
fi

echo
if [ "$FAIL" = "0" ]; then echo "ALL CHECKS PASSED"; else echo "SOME CHECKS FAILED -- do not proceed"; fi
echo
echo "Optional (~2 min): k=13 full run, expect EXPLORES=3599142 SUBSETS=9249911 MAXN=52"
echo "  /tmp/egx 13"
exit $FAIL
