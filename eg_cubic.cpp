// ===========================================================================
//  eg_cubic.cpp -- bounded-degree variant of the Erdos-Gyarfas P_k-free search.
//  Base: eg6x.cpp (pass 5 + pass 9). Adds two independent options.
//
//  -DMAXDEG=D   restrict the search to graphs of maximum degree <= D.
//
//    SOUNDNESS. {Delta <= D} is closed under induced subgraphs, so the class
//    {Delta <= D, P_k-free} is hereditary and Hegde-Sandeep-Shashank's Lemma 1
//    applies unchanged: any induced subgraph of a counterexample in the class is
//    itself in the class, so a minimal counterexample has no proper induced
//    subgraph of min degree >= 3. badEdge() runs AFTER the edge is in adj, and
//    degrees only grow within a branch, so rejecting the instant a degree
//    exceeds D is valid -- no completion can re-enter the class.
//
//    With D=3, "delta >= 3 and Delta <= 3" means exactly CUBIC, so a True result
//    at rung k proves: every cubic P_k-free graph has a cycle of length a power
//    of two. Carr (arXiv:2605.22844) shows every REGULAR minimal counterexample
//    is cubic and that >= 4/7 of the vertices of any minimal counterexample have
//    degree exactly 3, so this is where the difficulty concentrates.
//
//    VALIDATED against the original authors' implementation with the same cap
//    patched in (github.com/rbsandeep/Erdos-Gyarfas): exact agreement on
//    EXPLORES, SUBSETS and MAXN at every k from 3 to 14. Two codebases sharing
//    no source. See validate.sh stage 8.
//
//    MEASURED (x86-64, gcc 13.3, -O3): cubic reaches k=18 in 75 s with
//    EXPLORES=3,281,773 -- four rungs past the unrestricted ladder, which needs
//    1,435,716,298 explores at k=14. Delta<=4 gives k=14 in 1,421,470, a
//    thousand-fold reduction. k=19 exceeds 280 s here; the per-rung growth rate
//    is NOT yet pinned down and should not be extrapolated from five points.
//
//  -DEXTREMAL   record the largest P_K-free graph built, the graph of smallest
//    total degree deficiency D(G) = sum_v max(0, 3 - deg(v)), and min D at every
//    size n. Graphs go to stdout, summary to stderr. Costs a little speed; the
//    counts are unaffected (verified identical to a plain build).
//
//    NOTE. D(G) = 3n - 2E exactly when Delta <= 3, so "min D at size n" is the
//    same question as "max edges at size n", and D = n (mod 2) is forced. A
//    cubic counterexample is D = 0.
//
//    BUG THIS EXPOSED. The original processNode updates MAXN_SEEN BEFORE the
//    `if (pk) return;` guard, so every MAXN this project has reported is the
//    largest graph VISITED -- including states holding an induced P_K that are
//    rejected on the spot. Measured at k=14/17/18, maxn_visited is always
//    exactly maxn_PkFREE + 1. So k=14's MAXN=72 means the largest genuinely
//    P_14-free graph built has 71 vertices. Harmless for the theorem, wrong in
//    a writeup. This file reports both.
//
//  -DPOSCTRL_MAX=n  forbid only power-of-2 cycles up to length n (test builds).
//    With MAXDEG=3 and POSCTRL_MAX=8 at k=18 the search reconstructs a
//    24-vertex cubic graph with no 4- or 8-cycle, 330 16-cycles, P_18-free with
//    an induced P_17 -- every property of the Markstrom graph, and 24 is
//    Markstrom's (2004) proved minimum. Prints a banner; NOT a valid EG run.
//
//  Usage:  ./eg_cubic <k> [split_depth task_lo ntasks [task_hi]]
// ===========================================================================
// ===========================================================================
//  PASS 9 -- removes the full-rescan induced-path fallback entirely.
//  Base: eg_fast6.cpp (pass 5, Tarjan blockOf).  Search tree UNCHANGED.
//
//  --- THE CHANGE ---
//  Partition the induced P_K's of G by whether they contain u (the active
//  vertex of the current subsetDFS chain):
//
//        hasPk(G)  ==  hasPk(G-u)  ||  hasPkContaining(u)
//
//  Inside one subsetDFS chain the ONLY edges ever added are incident to u, so
//  G-u is exactly the parent graph that processNode extended -- and
//  processNode extends a graph ONLY when that graph is P_K-free (`if (pk)
//  return;` guards it).  The root chain is seeded with a path on K vertices,
//  whose G-u has K-1 vertices and so cannot contain a P_K either.  Therefore
//  hasPk(G-u) is FALSE at every call site, by construction, and
//
//        hasPk(G)  ==  hasPkContaining(u)          identically.
//
//  fullHasPk()'s scan over ~N-1 roots was re-deriving a fact the search
//  invariant already guarantees.  All of its work outside u's own
//  neighbourhood was provably wasted -- which is exactly why 61.4% of those
//  calls returned false after exhausting every root.  hasPkContaining()
//  branches out of adj[u] (small, and it does not grow with N), so the cost
//  that used to scale with N no longer does.  This matters more at k=15 than
//  at k=13, not less.
//
//  Exact identity, not a heuristic -- no branch is added or removed.
//
//  --- VALIDATION (all performed, not assumed) ---
//  * Bit-identical EXPLORES/SUBSETS/MAXN at k=9,10,11,12,13.  k=13 gives
//    EXPLORES=3599142 SUBSETS=9249911 MAXN=52.
//  * Cross-checked against the ORIGINAL AUTHORS' reference implementation
//    (github.com/rbsandeep/Erdos-Gyarfas, counters added to explore()):
//    exact agreement on all three counters at k=3..11.  Shares no code.
//  * -DVERIFY build computes hasPkContaining(u) AND the old fullHasPk() on
//    every call and aborts on disagreement: 0 disagreements in 181,519 calls
//    over full k=9..12 runs.
//  * Branch-point counts identical to eg_fast6 at k=14 and k=15 scale
//    (depths 8/10/12), i.e. the tree is unchanged well past where the full
//    search can be run to completion here.
//
//  --- MEASURED (x86-64, gcc 13.3, -O3 -flto -march=native, 1 core) ---
//     k=12:  eg_fast6 5.46 s -> 3.52 s    k=13:  109.80 s -> 71.81 s (1.53x)
//     induced-path DFS nodes at k=12: 325.3M -> 75.8M (-77%)
//     cyc_nodes unchanged at 181,637,388, confirming the tree did not move.
//  Speedup grows with k (1.30x at k=12, 1.53x at k=13 on this lineage), as
//  the argument predicts.  RE-MEASURE ON THE M4 before committing.
//
//  --- ALSO NEW: task-range sharding ---
//    ./eg <k> <split_depth> <task_lo> <ntasks> <task_hi>
//  One process walks the prefix ONCE and then runs task ids [task_lo,task_hi).
//  The old 5-argument form still works and is unchanged (task_hi = task+1).
//  Rationale: every shard re-walks the whole tree above split_depth.  At k=15
//  that prefix costs 0.25 s (depth 8) / 2.98 s (depth 12) per PROCESS, so the
//  195k-shard depth-12 plan would have burned ~170 CPU-hours re-deriving the
//  same prefix.  Chunking ~500 task ids per process makes that ~0.3 CPU-h
//  while keeping depth-12 load balance.  Verified: range-mode sums reproduce
//  the serial counts exactly at k=11 for 1/2/3/17-process splits and for the
//  legacy 5-arg form.
//
//  --- NOT INCLUDED: the pass-7 Markstrom/Carr prune ---
//  Deliberately absent.  Carr (arXiv:2605.22844) is real, but defines a
//  minimal counterexample as one of "minimum possible order AND SIZE"; the
//  independent-set property comes from deleting an edge between two degree>=4
//  vertices, which needs SIZE minimality.  Hegde-Sandeep-Shashank's Lemma 1
//  needs minimality under INDUCED SUBGRAPHS (the only reading under which
//  their Theorem 3 follows -- an induced-subgraph-minimal counterexample
//  inside a P_k-free H inherits P_k-freeness).  The two do not compose:
//  G*-uv is a spanning, not induced, subgraph, and deleting an edge can
//  CREATE induced paths, so you cannot get both properties on one graph.
//  Resolve this before using the prune in anything that claims P_15.
// ===========================================================================
// ===========================================================================
//  Erdos-Gyarfas P_k-free verifier -- pass 5.
//
//  ~6.4% faster than pass 4 (eg_fast5.cpp), measured same-box same-call at k=13:
//     pass 4:  141.57 s      pass 5:  133.04 s
//  Search tree UNCHANGED. Verified bit-identical counts at k=10,11,12,13:
//     k=12  EXPLORES=228536   SUBSETS=615003   MAXN=44
//     k=13  EXPLORES=3599142  SUBSETS=9249911  MAXN=52
//  Shard sums reproduce serial counts exactly (verified k=11, split_depth=6, 8 shards).
//
//  --- WHAT'S NEW IN PASS 5 ---
//  4. Dead-code removal. `BAN` was assigned 0 and never written again anywhere in
//     pass 4 -- every use (`~BAN` in the hottest function, a skip check in fullHasPk)
//     was a permanent no-op. `distArr` was declared and never referenced at all.
//     Small, real, ~1.5-2% -- -O2 was likely already folding most of this away.
//  5. Early-exit block search. blockOf() ran a full Tarjan pass over the WHOLE
//     graph every call, even though badEdge only wants the ONE block containing
//     the new edge. Added a FOUND flag that stops the DFS the instant that block
//     closes, instead of finishing the rest of the (possibly connected-to-everything)
//     graph. ~5% -- smaller than blockOf's 20%-of-cycles share would suggest, because
//     the calls that matter (bsz>=16) tend to need a large chunk of the graph
//     explored anyway to size a genuinely large block correctly.
//  Combined with -O3 -flto -march=native (see USAGE): ~6.4% total over pass 4.
//  -O3 alone is a wash-to-slightly-worse, matching pass 4's own -march=native
//  finding -- this workload is branch/recursion-bound, not loop-bound. Only the
//  full combination showed a consistent win.
//
//  --- TRIED AND REJECTED IN PASS 5 (do not re-attempt) ---
//  i. Try throughEdge() before fullHasPk() when a cached witness gets chorded.
//     Valid reasoning (a P_K through the new edge is a real witness either way,
//     so this can only change WHICH cheap-vs-expensive path finds the answer,
//     never the answer itself) but a net loss: measured 31.2% hit rate
//     (48382/155084 chorded cases rescued at k=12) yet ~6% SLOWER overall --
//     the cost of the 68.8% failed attempts (which still fall through to
//     fullHasPk anyway) outweighs what the hits save. Counts were identical;
//     rejected on speed, not correctness.
//
//  --- STILL OPEN, NOT ATTEMPTED (bigger lever, needs real care) ---
//  blockOf is still ~20% of cycles even after the early-exit. A fully incremental
//  biconnected-components structure (block-cut tree updated on edge add/remove
//  instead of recomputed from scratch) could cut this further, but the search
//  backtracks constantly (edges added AND removed every level), so this needs a
//  real dynamic-connectivity data structure, not a simple cache -- meaningfully
//  higher implementation risk than anything above. Worth it only if pass 5 still
//  isn't fast enough after parallelizing.
//
//  --- USAGE ---
//    g++ -O3 -flto -march=native -o eg eg_fast6.cpp   (-DPROF for internal counters)
//    ./eg <k>                               serial
//    ./eg <k> <split_depth> <task> <ntasks> one shard
//  Exit 100 means a counterexample was found and printed to stdout.
//  -march=native is per-machine: rebuild on whatever box actually runs the job,
//  don't copy a compiled binary between different CPUs.
//  Shards are independent and resumable; see run_cloud.sh + run_shard.sh
//  (tested: k=11 split 8 ways matches the serial count, and a rerun correctly
//  skips shards already marked DONE).
// ===========================================================================
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <chrono>

#ifdef PROF
#define CNT(x) ((x)++)
#else
#define CNT(x) ((void)0)
#endif

typedef unsigned __int128 u128;
static const int MAXN = 128;

static inline int pc(u128 x) {
    return __builtin_popcountll((uint64_t)x) + __builtin_popcountll((uint64_t)(x >> 64));
}
static inline int ctz(u128 x) {
    uint64_t lo = (uint64_t)x;
    return lo ? __builtin_ctzll(lo) : 64 + __builtin_ctzll((uint64_t)(x >> 64));
}
#define BIT(i) (((u128)1) << (i))

static int K, N;
static u128 adj[MAXN];
static u128 NEAR[MAXN];
static u128 CORE;
static int disc_[MAXN], low_[MAXN], tim_;
static int dstamp_[MAXN], dcur_ = 0;
static const int MAXE = MAXN * (MAXN - 1) / 2;   // 8128: a simple graph on
static int esU[MAXE], esV[MAXE], esp_;          // MAXN vertices cannot have
                                                // more edges, and Tarjan pushes
                                                // each edge at most once, so
                                                // esp_ can never overflow.
static int TU_, TV_; static u128 BLK_; static bool BLK_FOUND_;
static unsigned long long SKIP_CORE=0, SKIP_BLK=0, DEEP_RUN=0;   // NEAR[r] = vertices within distance r of the BFS source
static u128 ALLV;
static unsigned long long NODES = 0, EXPLORES = 0;
static int MAXN_SEEN = 0;
// ---- task splitting: every task walks the tree above SPLIT_DEPTH identically,
// then takes only the subtrees congruent to TASK mod NTASKS. Counts summed over
// tasks reproduce the serial counts exactly. ----
static int SPLIT_DEPTH = -1, TASK = 0, NTASKS = 1;
static int TASK_HI = -1;   // exclusive; -1 => single task (TASK_HI = TASK+1)
static unsigned long long PREFIX = 0;
static inline bool mine(int depth) { return SPLIT_DEPTH < 0 || depth >= SPLIT_DEPTH || TASK == 0; }

// instrumentation
static unsigned long long C_IND = 0, C_CYC = 0, C_FULL = 0, C_THRU = 0, C_HIT = 0;

// ----------------------------------------------------------------- BFS ----
// Level-synchronous BFS producing NEAR[] directly as bitmasks. The DFS only ever
// asks "is dist(w,u) <= rem", so storing the answer as a set lets the cycle search
// filter every candidate with one AND instead of a load-compare-branch per neighbour.
static void bfsNear(int src, int maxr) {
    u128 seen = BIT(src), frontier = BIT(src);
    int d = 0;
    NEAR[0] = seen;
    while (frontier && d < maxr) {
        u128 nxt = 0, f = frontier;
        while (f) { int v = ctz(f); f &= f - 1; nxt |= adj[v]; }
        nxt &= ~seen;
        if (!nxt) break;
        seen |= nxt; frontier = nxt; d++;
        NEAR[d] = seen;
    }
    for (int r = d + 1; r <= maxr; r++) NEAR[r] = seen;   // saturated
}

// -------------------------------------------- power-of-two cycle search ----
// A 4-cycle through {u,v} is u-v-x-y-u: x a neighbour of v, y a neighbour of u,
// x adjacent to y. That is two bitset intersections per neighbour of v -- no BFS,
// no DFS. 29% of all edge tests are decided here, so this also removes 29% of BFS.
static inline bool hasC4(int u, int v) {
    u128 A = adj[v] & ~BIT(u);
    u128 Bm = adj[u] & ~BIT(v);
    while (A) {
        int x = ctz(A); A &= A - 1;
        if (adj[x] & Bm) return true;
    }
    return false;
}
static bool dfsCyc(int cur, int target, int rem, u128 vis) {
    CNT(C_CYC);
    if (rem == 1) return (adj[cur] & ~vis & adj[target]) != 0;
    if (rem == 0) return (adj[cur] >> target) & 1;
    u128 cand = adj[cur] & ~vis & NEAR[rem];
    while (cand) {
        int w = ctz(cand); cand &= cand - 1;
        if (dfsCyc(w, target, rem - 1, vis | BIT(w))) return true;
    }
    return false;
}
static bool dfsCycDeep(int cur, int target, int rem, u128 vis) {
    CNT(C_CYC);
    if (rem == 1) return (adj[cur] & ~vis & adj[target]) != 0;
    if (rem == 0) return (adj[cur] >> target) & 1;
    u128 avail = CORE & ~vis;

    u128 cand = adj[cur] & avail & NEAR[rem];
    while (cand) {
        int w = ctz(cand); cand &= cand - 1;
        if (dfsCycDeep(w, target, rem - 1, vis | BIT(w))) return true;
    }
    return false;
}
// Hopcroft-Tarjan block decomposition. A cycle through edge {u,v} lies entirely
// inside the biconnected block containing that edge -- strictly stronger than
// the 2-core, both as a size bound and as a candidate mask.
static void bcc(int v, int parent) {
    dstamp_[v] = dcur_; disc_[v] = low_[v] = ++tim_;
    u128 c = adj[v];
    while (c) {
        int w = ctz(c); c &= c - 1;
        if (w == parent) continue;
        if (dstamp_[w] != dcur_) {
            esU[esp_] = v; esV[esp_] = w; esp_++;
            bcc(w, v);
            if (BLK_FOUND_) return;   // target block already closed somewhere below -- stop
            if (low_[w] < low_[v]) low_[v] = low_[w];
            if (low_[w] >= disc_[v]) {
                u128 vs = 0; bool hasE = false;
                while (esp_ > 0) {
                    int a = esU[esp_-1], b = esV[esp_-1]; esp_--;
                    vs |= BIT(a) | BIT(b);
                    if ((a==TU_&&b==TV_)||(a==TV_&&b==TU_)) hasE = true;
                    if (a==v && b==w) break;
                }
                if (hasE) { BLK_ = vs; BLK_FOUND_ = true; return; }
            }
        } else if (disc_[w] < disc_[v]) {
            esU[esp_] = v; esV[esp_] = w; esp_++;
            if (disc_[w] < low_[v]) low_[v] = disc_[w];
        }
    }
}
static u128 blockOf(int u, int v) {
    tim_ = 0; esp_ = 0; BLK_ = 0; TU_ = u; TV_ = v; dcur_++; BLK_FOUND_ = false;
    bcc(u, -1);
    return BLK_;
}
static u128 core2() {
    u128 core = 0;
    for (int i = 0; i < N; i++) core |= BIT(i);
    for (;;) {
        u128 drop = 0, c = core;
        while (c) { int x = ctz(c); c &= c - 1; if (pc(adj[x] & core) < 2) drop |= BIT(x); }
        if (!drop) break;
        core &= ~drop;
    }
    return core;
}
// POSCTRL_MAX (test builds only): forbid ONLY power-of-2 cycles up to this
// length.  Used as a POSITIVE CONTROL -- the whole k=3..14 result is a chain of
// NEGATIVE results ("no counterexample"), which is meaningless unless the search
// can actually find a counterexample when one exists.  With a truncated
// forbidden set, counterexamples are plentiful and the search must find them.
// A build with this defined prints a loud banner and is NOT a valid EG run.
static bool badEdge(int u, int v) {
#ifdef MAXDEG
    if (pc(adj[u]) > MAXDEG || pc(adj[v]) > MAXDEG) return true;
#endif
    if (N >= 4 && hasC4(u, v)) return true;
#ifdef POSCTRL_MAX
    if (POSCTRL_MAX < 8) return false;
#endif
    if (N < 8) return false;
    int maxt = 8; while ((maxt << 1) <= N) maxt <<= 1;
    bfsNear(u, maxt - 2);
    if (dfsCyc(v, u, 6, BIT(u) | BIT(v))) return true;      // C8
#ifdef POSCTRL_MAX
    if (POSCTRL_MAX < 16) return false;
#endif
    if (maxt < 16) return false;
    // Deep searches only. Every cycle vertex has degree >= 2, so it lies in the
    // 2-core; computing it here costs nothing because 98% of edge tests never
    // get this far.
    // Block gate for every deep search, not just C32.
    CORE = blockOf(u, v);
    int bsz = pc(CORE);
    if (bsz < 16) { SKIP_BLK++; return false; }
    DEEP_RUN++;
    if (dfsCycDeep(v, u, 14, BIT(u) | BIT(v))) return true;  // C16
#ifdef POSCTRL_MAX
    if (POSCTRL_MAX < 32) return false;
#endif
    if (maxt < 32 || bsz < 32) { SKIP_CORE++; return false; }
    for (int t = 32; t <= N; t *= 2) {
        if (t > bsz) continue;
        if (dfsCycDeep(v, u, t - 2, BIT(u) | BIT(v))) return true;
    }
    return false;
}

// ------------------------------------------------ induced P_K detection ----
static u128 WIT;   // vertex set of the most recently found induced P_K

// A vertex w may extend the path ending at `vert` iff w is a neighbour of vert,
// unmarked, and adjacent to no earlier path vertex. That last condition is a
// membership test in blocked = union of adj[] over the path minus its active end,
// which is maintained incrementally -- one OR per level. So the whole
// admissibility test becomes a single AND at the parent, and invalid candidates
// are never recursed into at all.
static bool indPath(int vert, int t, u128 marked, u128 blocked) {
    CNT(C_IND);
    if (t == 0) { WIT = marked; return true; }
    u128 cand = adj[vert] & ~marked & ~blocked;
    if (t == 1) { if (!cand) return false; WIT = marked | BIT(ctz(cand)); return true; }
    u128 nb = blocked | adj[vert];
    while (cand) {
        int w = ctz(cand); cand &= cand - 1;
        if (indPath(w, t - 1, marked | BIT(w), nb)) return true;
    }
    return false;
}
static int LASTROOT = 0;
static bool fullHasPk() {
    CNT(C_FULL);
    int m = N - 1;
    if (m <= 0) return false;
    if (LASTROOT >= m) LASTROOT = 0;
    for (int c = 0; c < m; c++) {
        int i = LASTROOT + c; if (i >= m) i -= m;
        if (indPath(i, K - 1, BIT(i), 0)) { LASTROOT = i; return true; }
    }
    return false;
}

// Two-ended version: b1/b2 are the blocked sets relative to each active end,
// both maintained incrementally across the end switch.
static bool grow(int e1, int n1, u128 b1, int e2, int n2, u128 b2, u128 marked) {
    CNT(C_IND);
    if (n1 == 0) {
        if (n2 == 0) { WIT = marked; return true; }
        return grow(e2, n2, b2, e1, 0, b1, marked);
    }
    u128 cand = adj[e1] & ~marked & ~b1;
    if (n1 == 1 && n2 == 0) { if (!cand) return false; WIT = marked | BIT(ctz(cand)); return true; }
    u128 nb1 = b1 | adj[e1];
    while (cand) {
        int w = ctz(cand); cand &= cand - 1;
        if (grow(w, n1 - 1, nb1, e2, n2, b2 | adj[w], marked | BIT(w))) return true;
    }
    return false;
}
static bool throughEdge(int u, int j) {
    CNT(C_THRU);
    u128 base = BIT(u) | BIT(j);
    for (int b = 0; b <= K - 2; b++)
        if (grow(j, b, adj[u], u, K - 2 - b, adj[j], base)) return true;
    return false;
}

// hasPk(G) == hasPk(G-u) || hasPkContaining(u).  Inside a subsetDFS chain the
// only edges added are incident to u, so G-u is the parent graph -- which
// processNode only ever extends when it is P_K-free.  So hasPk(G-u) is false by
// construction and hasPk(G) == hasPkContaining(u) identically.  See eg_fast12.
static unsigned long long C_CONTAINU = 0;
static bool hasPkContaining(int u) {
    CNT(C_CONTAINU);
    for (int b = 0; b + b <= K - 1; b++)
        if (grow(u, b, 0, u, K - 1 - b, 0, BIT(u))) return true;
    return false;
}


// Argument validation. Nonsense arguments used to be silently accepted: atoi()
// maps "#" and "EXPLORES=32291" to 0, giving split_depth=0 and ntasks=0, which
// makes subsetDFS return at once and prints "EXPLORES=1 SUBSETS=0 MAXN=0" as if
// it were a result. (zsh does NOT treat # as a comment interactively, so a
// pasted trailing comment becomes argv.) Silent wrong answers are the failure
// mode that has cost this project the most; refuse and explain instead.
static bool allDigits(const char* s) {
    if (!s || !*s) return false;
    for (const char* p = s; *p; p++) if (*p < '0' || *p > '9') return false;
    return true;
}
static void usageDie(const char* prog, const char* why, const char* bad) {
    fprintf(stderr, "FATAL: %s%s%s\n", why, bad ? ": " : "", bad ? bad : "");
    fprintf(stderr, "Usage: %s <k> [split_depth task_lo ntasks [task_hi]]\n", prog);
    fprintf(stderr, "Note: zsh does not treat # as a comment on the command line.\n"
                    "      Strip any trailing comment before running.\n");
    exit(2);
}

// ------------------------------------------------------------- search ----
static void subsetDFS(int start, int u, int pk, u128 wit, int depth);

#ifdef EXTREMAL
// Record (a) the LARGEST graph the search ever builds, and (b) the graph that
// comes CLOSEST to being a counterexample, measured by total degree deficiency
//        D(G) = sum over v of max(0, 3 - deg(v))
// The theorem is exactly the claim that D > 0 always. min D is how much margin
// the search leaves; the graph attaining it is the hardest near-miss.
static int BEST_N = 0, MIN_DEF = 1<<30, MIN_DEF_N = 0;
static int DEF_BY_N[MAXN];
static u128 BEST_G[MAXN], MIN_DEF_G[MAXN];
static void snap(u128* dst) { for (int i = 0; i < N; i++) dst[i] = adj[i]; }
#endif
static void processNode(int pk, u128 wit, int depth) {
    if (mine(depth)) { NODES++; if (N > MAXN_SEEN) MAXN_SEEN = N; }
    if (pk) return;
#ifdef EXTREMAL
    if (N > BEST_N) { BEST_N = N; snap(BEST_G); }
    { int def = 0;
      for (int i = 0; i < N; i++) { int d = pc(adj[i]); if (d < 3) def += 3 - d; }
      if (def < MIN_DEF) { MIN_DEF = def; MIN_DEF_N = N; snap(MIN_DEF_G); }
      if (def < DEF_BY_N[N]) DEF_BY_N[N] = def; }
#endif
    int anchor = -1;
    for (int i = N - 1; i >= 0; i--) if (pc(adj[i]) < 3) { anchor = i; break; }
    if (anchor < 0) {
        printf("COUNTEREXAMPLE on %d vertices\n", N);
        for (int i = 0; i < N; i++) {
            printf("%d:", i);
            u128 c = adj[i];
            while (c) { int w = ctz(c); c &= c - 1; printf(" %d", w); }
            printf("\n");
        }
        exit(100);
    }
    if (N >= MAXN) { fprintf(stderr, "MAXN exceeded\n"); exit(2); }
    int nn = N; N++;
    adj[nn] = BIT(anchor); adj[anchor] |= BIT(nn);

    int cpk; u128 cwit = 0;
    // Parent is P_K-free and nn is pendant, so any new induced P_K contains nn;
    // degree 1 forces it to be an endpoint. One DFS root instead of N-1.
    cpk = indPath(nn, K - 1, BIT(nn), 0) ? 1 : 0;
    if (cpk) cwit = WIT;
    if (mine(depth)) EXPLORES++;
    subsetDFS(0, nn, cpk, cwit, depth + 1);

    adj[anchor] &= ~BIT(nn); adj[nn] = 0; N--;
}

static void subsetDFS(int start, int u, int pk, u128 wit, int depth) {
    if (depth == SPLIT_DEPTH) {
        unsigned long long id = PREFIX++ % (unsigned long long)NTASKS;
        if (id < (unsigned long long)TASK || id >= (unsigned long long)TASK_HI) return;
    }
    processNode(pk, wit, depth);
    for (int j = start; j < u; j++) {
        if ((adj[u] >> j) & 1) continue;
        adj[u] |= BIT(j); adj[j] |= BIT(u);
        if (!badEdge(u, j)) {
            int cpk; u128 cwit = 0;
            if (pk) {
                // The cached witness dies only if the new edge is a chord of it.
                if (((wit >> u) & 1) && ((wit >> j) & 1)) {
                    cpk = hasPkContaining(u) ? 1 : 0;
                    if (cpk) cwit = WIT;
#ifdef VERIFY
                    { int ref = fullHasPk() ? 1 : 0;
                      if (ref != cpk) { fprintf(stderr, "VERIFY FAIL N=%d u=%d j=%d\n", N, u, j); abort(); }
                      C_CONTAINU++; }
#endif
                } else { CNT(C_HIT); cpk = 1; cwit = wit; }
            } else {
                cpk = throughEdge(u, j) ? 1 : 0;
                if (cpk) cwit = WIT;
            }
            subsetDFS(j + 1, u, cpk, cwit, depth + 1);
        }
        adj[u] &= ~BIT(j); adj[j] &= ~BIT(u);
    }
}

int main(int argc, char **argv) {
    if (argc < 2) { printf("usage: %s <k> [split_depth task ntasks]\n", argv[0]); return 1; }
    if (argc >= 5) { SPLIT_DEPTH = atoi(argv[2]); TASK = atoi(argv[3]); NTASKS = atoi(argv[4]);
                     TASK_HI = (argc >= 6) ? atoi(argv[5]) : TASK + 1;
                     if (SPLIT_DEPTH < 1)                  usageDie(argv[0], "split_depth must be >= 1", argv[2]);
                     if (NTASKS < 1)                       usageDie(argv[0], "ntasks must be >= 1", argv[4]);
                     if (TASK < 0 || TASK >= NTASKS)       usageDie(argv[0], "task_lo must be in [0,ntasks)", argv[3]);
                     if (TASK_HI <= TASK || TASK_HI > NTASKS) usageDie(argv[0], "task_hi must be in (task_lo,ntasks]", argc >= 6 ? argv[5] : "(implicit)");
                   }
#ifdef POSCTRL_MAX
    fprintf(stderr, "*** POSITIVE-CONTROL BUILD: forbidding only power-of-2 cycles <= %d."
                    "  NOT A VALID ERDOS-GYARFAS RUN. ***\n", POSCTRL_MAX);
#endif
#ifdef EXTREMAL
    for (int i = 0; i < MAXN; i++) DEF_BY_N[i] = 1<<30;
#endif
    if (argc < 2) usageDie(argv[0], "missing k", 0);
    if (!allDigits(argv[1])) usageDie(argv[0], "k is not a number", argv[1]);
    if (argc == 3 || argc == 4) usageDie(argv[0], "sharding needs split_depth, task_lo AND ntasks", 0);
    if (argc > 6) usageDie(argv[0], "too many arguments (stray shell comment?)", argv[6]);
    for (int i = 2; i < argc; i++)
        if (!allDigits(argv[i])) usageDie(argv[0], "argument is not a number", argv[i]);
    K = atoi(argv[1]);
    if (K < 3) { printf("No counter example among P_k-free graphs\n"); return 0; }
    if (K >= MAXN) usageDie(argv[0], "k must be below MAXN=128 (adjacency array bound)", argv[1]);
    auto t0 = std::chrono::high_resolution_clock::now();
    memset(adj, 0, sizeof(adj));
    ALLV = 0; for (int i = 0; i < MAXN; i++) ALLV |= BIT(i);
    N = K;
    for (int i = 0; i + 1 < K; i++) { adj[i] |= BIT(i + 1); adj[i + 1] |= BIT(i); }
    // The seed graph IS a path on K vertices, i.e. an induced P_K: witness = all.
    u128 seed = 0;
    for (int i = 0; i < K; i++) seed |= BIT(i);
    if (mine(0)) EXPLORES++;
    subsetDFS(0, K - 1, 1, seed, 0);
    auto t1 = std::chrono::high_resolution_clock::now();
    double s = std::chrono::duration<double>(t1 - t0).count();
    printf("k=%d  no counterexample  time %.4f s\n", K, s);
    fprintf(stderr, "EXPLORES=%llu SUBSETS=%llu MAXN=%d\n", EXPLORES, NODES, MAXN_SEEN);
#ifdef EXTREMAL
#ifdef EXTREMAL
    for (int i = 1; i < MAXN; i++) if (DEF_BY_N[i] < (1<<30)) fprintf(stderr, "DEFN %d %d\n", i, DEF_BY_N[i]);
#endif
    fprintf(stderr, "EXTREMAL maxn_visited=%d maxn_PkFREE=%d min_deficiency=%d at_n=%d\n", MAXN_SEEN, BEST_N, MIN_DEF, MIN_DEF_N);
    printf("#LARGEST n=%d\n", BEST_N);
    for (int i = 0; i < BEST_N; i++) { printf("%d:", i);
        for (int j = 0; j < BEST_N; j++) if ((BEST_G[i]>>j)&1) printf(" %d", j); printf("\n"); }
    printf("#MINDEF n=%d deficiency=%d\n", MIN_DEF_N, MIN_DEF);
    for (int i = 0; i < MIN_DEF_N; i++) { printf("%d:", i);
        for (int j = 0; j < MIN_DEF_N; j++) if ((MIN_DEF_G[i]>>j)&1) printf(" %d", j); printf("\n"); }
#endif
    fprintf(stderr, "DEEP skip_by_core=%llu skip_by_block=%llu ran=%llu\n",SKIP_CORE,SKIP_BLK,DEEP_RUN);
    fprintf(stderr,"PROFILE ind_nodes=%llu cyc_nodes=%llu full=%llu thru=%llu witness_hit=%llu\n",
            C_IND, C_CYC, C_FULL, C_THRU, C_HIT);
    return 0;
}
