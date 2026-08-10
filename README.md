# Erdős–Gyárfás P_k-free ladders

Computational verification extending Hegde, Sandeep & Shashank
([arXiv:2410.22842](https://arxiv.org/abs/2410.22842)). This repository establishes three
results: **(a)** the Erdős–Gyárfás P_k-free ladder is verified at **k = 14**, answering the
k = 14 instance of the open question posed in that paper; **(b)** a **cubic ladder** (Δ ≤ 3)
is carried through **k = 21**; and **(c)** their Theorem 2 line — forbidding only C4 and C8 —
is extended from **P12 to P14**. All counters below are reproducible from the sources of
record committed here; the provenance chain (SHA-256 of every source file) is recorded at the
end.

## Build and verify

The commands below are identical on macOS and Linux; on macOS `g++` resolves to Apple
clang, on Linux to GCC, and the search counters agree on both.

```bash
$ g++ -O3 -flto -o /tmp/v_eg6x eg6x.cpp
$ /tmp/v_eg6x 9
EXPLORES=511 SUBSETS=1930 MAXN=20
$ /tmp/v_eg6x 11
EXPLORES=22338 SUBSETS=69453 MAXN=35

$ g++ -O3 -flto -DMAXDEG=3 -o /tmp/v_cub eg_cubic.cpp
$ /tmp/v_cub 11
EXPLORES=965 SUBSETS=3679 MAXN=22

$ g++ -O3 -flto -DPOSCTRL_MAX=8 -o /tmp/v_s8 eg6x.cpp
$ /tmp/v_s8 9
EXPLORES=511 SUBSETS=2024 MAXN=20

$ g++ -O3 -flto -o /tmp/v_tbe test_badedge.cpp && /tmp/v_tbe
ALL PASSED  (14597 checks, 0 failures)
```

Counter lines are written to stderr. The check tally shown is for the committed (hardened)
test; see Verification for the as-shipped platform note.

### Quickstart

```bash
$ g++ -O3 -flto -o eg6x eg6x.cpp
$ ./eg6x 9
EXPLORES=511 SUBSETS=1930 MAXN=20
```

## Counter conventions

> EXPLORES = pendant extensions performed plus one for the seed. SUBSETS =
> subset-enumeration states visited, including states rejected for containing an induced
> P_k. MAXN = largest vertex count visited; the largest P_k-free graph constructed has
> MAXN-1 vertices.

## Results

### Main ladder (k = 3 … 14)

| k | EXPLORES | SUBSETS | MAXN |
|---|---|---|---|
| 3 | 2 | 3 | 4 |
| 4 | 2 | 3 | 5 |
| 5 | 3 | 8 | 6 |
| 6 | 21 | 57 | 10 |
| 7 | 69 | 217 | 13 |
| 8 | 124 | 425 | 15 |
| 9 | 511 | 1930 | 20 |
| 10 | 3007 | 10422 | 27 |
| 11 | 22338 | 69453 | 35 |
| 12 | 228536 | 615003 | 44 |
| 13 | 3599142 | 9249911 | 52 |
| 14 | 1435716298 | 3586981712 | 72 |

### Cubic ladder, Δ ≤ 3 (k = 3 … 21)

| k | EXPLORES | SUBSETS | MAXN |
|---|---|---|---|
| 3 | 2 | 3 | 4 |
| 4 | 2 | 3 | 5 |
| 5 | 3 | 8 | 6 |
| 6 | 14 | 32 | 9 |
| 7 | 41 | 110 | 12 |
| 8 | 57 | 182 | 13 |
| 9 | 164 | 534 | 15 |
| 10 | 384 | 1334 | 17 |
| 11 | 965 | 3679 | 22 |
| 12 | 3427 | 11499 | 25 |
| 13 | 10859 | 33496 | 27 |
| 14 | 32291 | 104596 | 31 |
| 15 | 78921 | 286738 | 36 |
| 16 | 202374 | 780067 | 40 |
| 17 | 891339 | 3230120 | 53 |
| 18 | 3281773 | 11645496 | 54 |
| 19 | 16958114 | 54917253 | 57 |
| 20 | 185597884 | 552610107 | 67 |
| 21 | 2689119426 | 7849538197 | 81 |

### Strong form — C4/C8 only (k = 9 … 14)

Rungs k = 3 … 8 coincide with the main ladder above.

| k | EXPLORES | SUBSETS | MAXN |
|---|---|---|---|
| 9 | 511 | 2024 | 20 |
| 10 | 3012 | 14104 | 27 |
| 11 | 22821 | 198678 | 35 |
| 12 | 247753 | 4532410 | 45 |
| 13 | 6160617 | 229076510 | 57 |
| 14 | 5329843087 | 1162184565435 | 83 |

Rung 14 completed 2026-08-10: 1.162 x 10^12 subset states across a 3000-task depth-10
sharded partition with exact-coverage aggregation (the 12->13->14 subset growth ratios are
50.5x and 5073x). Verification posture: rungs 3-13 carry two-codebase and two-architecture
confirmation as described above; rung 14 is to date a single-partition computation on one
machine, with the sharded counter-sum mechanism verified count-exact against serial totals
on this exact build at k=11 and k=13. Independent replication is invited.

## Verification

Agreement with the original authors' implementation (freshly cloned, counters added,
otherwise unmodified) at every rung 3..13 of the main ladder, 3..14 cubic, and 3..12
strong-form; independent replication on x86-64/Linux/GCC of main k<=13, cubic k<=19,
strong k=13; k=14 confirmed by two different sharded partitions plus a serial run of a
byte-identical binary; the sharded counter-sum mechanism verified against serial totals
across 34 configurations; the cycle detector differential-tested against brute force (pass
criterion: 0 failures; the check tally is libc-rand()-dependent as shipped — 14,125
observed on Linux/glibc, 14,223 on macOS libc). As of the hardened test, the differential
suite is platform-independent: 14,597 checks, 0 failures, identical on macOS/clang and
Linux/GCC. Markström note: the unguided search at
k=18 reconstructs one of Markström's four minimum 24-vertex cubic graphs with no C4 or C8
(isomorphic to file 2 in the special-graphs branch of the authors' repository).

## Provenance

SHA-256 of the sources of record, as committed after the hardening patch:

```
a11cee709d99d44eda150a5652aabf78093998c89fc7f1e6f9c3a9773f0af8ba  eg6x.cpp
4c43a268da5d35f13b43f0431a2c716adbc9cf964cfe81c7426e7a1c62941dc0  eg_cubic.cpp
6c37b7f9affd8e82a2d19209f34dd891dc5794315ae56c2d2ce582720a5f48bb  test_badedge.cpp
2d00a3304a66f36a223e3534b1960e252641d6ca78a00f8c1b0bccbd66d85648  validate.sh
a95a696d2de998f53711b0c2027a6f72950c53191c74fd165031883558da94f5  run_shard.sh
ed59b7264822d175bd50dd567d72d4cdb5920b82b9d7565ab62fd5eac6cf0048  run_cloud.sh
1846c9ea8b3cf3fd72ebd7618d90cebed0d300f7266f1741538807abba38ad19  markstrom_24.txt
```

The results tables above were produced by the pre-hardening sources of record, whose
SHA-256 were:

```
481c60a1c37ba8d969f264fb08238c085b4979121e8f44afc00afeb5e9e84508  eg6x.cpp
574f6bcd2e8340eb331834b593d6d090dc3e492877c316c893384ad8f0809b91  eg_cubic.cpp
8918e1a35a1b830c82ef44019edad80c40e8e6005a1e8ac0ca5b1de4f46da0fa  test_badedge.cpp
```

The hardening patch (k upper-bound guard in `eg6x.cpp` and `eg_cubic.cpp`; deterministic
xorshift RNG in `test_badedge.cpp`) is count-neutral and verified: eg6x k=11/k=12 and cubic
k=11/k=12 counters are unchanged, and the differential suite passes with 0 failures on both
macOS/clang and Linux/GCC. The four remaining files (`validate.sh`, `run_shard.sh`,
`run_cloud.sh`, `markstrom_24.txt`) are byte-identical across both commits.

The k=14 main-ladder runs used an earlier source revision, sha256
1299ea3201df874f2acbc5a7cc127deef7350455692fc4d15a3e7ae9cfe3413c; the delta to the
committed source is count-neutral, verified at k=13. A note on pruning: the degree->=4
vertex independence property of Carr ([arXiv:2605.22844](https://arxiv.org/abs/2605.22844))
is NOT used as a prune; Carr's minimality is by order and size, the search's completeness
lemma requires induced-subgraph minimality, and the two do not compose.
