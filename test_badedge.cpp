// test_badedge.cpp -- independent validation of badEdge(), the power-of-2 cycle
// detector, against a dead-simple brute-force oracle.
//
// WHY THIS EXISTS.  badEdge is heavily pruned: a bitmask C4 test, a BFS
// distance filter (NEAR[]), a biconnected-block gate, and a loop over deep
// lengths 32, 64, ...  Which of those paths is even REACHABLE depends on N:
//
//     maxt = largest power of 2 <= N       (deep loop runs t while t <= N, bsz)
//
//   k<=10  MAXN_SEEN<=27  ->  lengths 4, 8, 16      exercised
//   k<=13  MAXN_SEEN<=52  ->  lengths 4, 8, 16, 32  exercised
//   k=14   MAXN_SEEN=64   ->  length 64 becomes reachable FOR THE FIRST TIME
//
// So every validation done at k<=13 -- including the exact agreement with the
// original authors' implementation, which only reaches k=11 -- was structurally
// incapable of testing the 64-cycle path.  It first went live in the k=14
// production run, unvalidated, and gets much more reachable at k=15 where N is
// expected around 75.  These tests close that gap.
//
//   g++ -O2 -o test_badedge test_badedge.cpp && ./test_badedge

#define main eg_unused_main
#include "eg6x.cpp"
static unsigned long long prand_state;
static int prand() {
    prand_state ^= prand_state << 13;
    prand_state ^= prand_state >> 7;
    prand_state ^= prand_state << 17;
    return (int)((prand_state >> 33) & 0x3fffffff);
}
#undef main

#include <cstdlib>

static long long BF_NODES = 0;

// Brute force: is there a simple cycle of EXACT length L through edge (u,v)?
// No distance filter, no block gate, no cleverness -- walk every simple path.
static bool bfPath(int cur, int target, int rem, u128 vis) {
    BF_NODES++;
    if (rem == 0) return (adj[cur] >> target) & 1;
    u128 cand = adj[cur] & ~vis;
    while (cand) {
        int w = ctz(cand); cand &= cand - 1;
        if (bfPath(w, target, rem - 1, vis | BIT(w))) return true;
    }
    return false;
}
static bool bruteBad(int u, int v, int maxLen) {
    for (int L = 4; L <= N && L <= maxLen; L *= 2)
        if (bfPath(v, u, L - 2, BIT(u) | BIT(v))) return true;
    return false;
}

static void clearG() { for (int i = 0; i < MAXN; i++) adj[i] = 0; }
static void addE(int a, int b) { adj[a] |= BIT(b); adj[b] |= BIT(a); }

static int fails = 0, checks = 0;
static void expect(const char* what, bool got, bool want) {
    checks++;
    if (got != want) { fails++; printf("  FAIL %-46s got=%d want=%d\n", what, got, want); }
    else             { printf("  pass %-46s (%s)\n", what, got ? "forbidden" : "safe"); }
}

int main() {
    K = 20;   // irrelevant to badEdge, but must be set
    char buf[128];

    // ---- 1. pure cycles C_n: the only cycle present has length n, so badEdge
    //         must fire exactly when n is a power of two. n>=64 exercises t=64.
    printf("== 1. pure cycles C_n (badEdge true iff n is a power of 2) ==\n");
    int ns[] = {16, 17, 31, 32, 33, 40, 62, 63, 64, 65, 66, 70, 80, 100, 127};
    for (unsigned i = 0; i < sizeof(ns)/sizeof(ns[0]); i++) {
        int n = ns[i];
        clearG(); N = n;
        for (int j = 0; j + 1 < n; j++) addE(j, j + 1);
        addE(n - 1, 0);                       // closing edge under test
        bool pow2 = (n & (n - 1)) == 0;
        snprintf(buf, sizeof buf, "C_%d closing edge", n);
        expect(buf, badEdge(n - 1, 0), pow2);
    }

    // ---- 2. a 64-cycle embedded in a bigger graph, with decorations that must
    //         not confuse the block gate. This is the shape k=15 will actually
    //         produce: N around 70-80 with one large biconnected block.
    printf("\n== 2. C_64 embedded in larger graphs (t=64 path, positive) ==\n");
    for (int extra = 1; extra <= 16; extra += 5) {
        clearG(); N = 64 + extra;
        for (int j = 0; j < 63; j++) addE(j, j + 1);
        addE(63, 0);
        for (int j = 0; j < extra; j++) addE(64 + j, (j == 0) ? 0 : 64 + j - 1);  // pendant tail
        snprintf(buf, sizeof buf, "C_64 + tail of %d", extra);
        expect(buf, badEdge(63, 0), true);
    }

    // ---- 3. near-misses: 63- and 65-cycles decorated up past N=64 so that
    //         maxt==64 and the t=64 search RUNS but must find nothing.
    printf("\n== 3. t=64 search runs but must find nothing (negative) ==\n");
    int negs[] = {63, 65, 66, 67};
    for (unsigned i = 0; i < sizeof(negs)/sizeof(negs[0]); i++) {
        int n = negs[i];
        clearG(); N = (n < 64) ? 70 : n;
        for (int j = 0; j + 1 < n; j++) addE(j, j + 1);
        addE(n - 1, 0);
        for (int j = n; j < N; j++) addE(j, (j == n) ? 0 : j - 1);
        snprintf(buf, sizeof buf, "C_%d (N=%d, maxt=64)", n, N);
        expect(buf, badEdge(n - 1, 0), false);
    }

    // ---- 4. two disjoint blocks: the block gate must not let a cycle in ONE
    //         block mask a query about an edge in the OTHER.
    printf("\n== 4. block gate isolation ==\n");
    clearG(); N = 96;
    for (int j = 0; j < 63; j++) addE(j, j + 1);
    addE(63, 0);                                  // C_64 on 0..63  (forbidden)
    for (int j = 64; j < 95; j++) addE(j, j + 1);
    addE(95, 64);                                 // C_32 on 64..95 (forbidden)
    addE(0, 64);                                  // bridge, in no cycle at all
    expect("edge inside the C_64 block",  badEdge(63, 0),  true);
    expect("edge inside the C_32 block",  badEdge(95, 64), true);
    expect("bridge between the blocks",   badEdge(0, 64),  false);

    // ---- 5. randomized differential vs brute force, lengths 4/8/16.
    //         Every edge of every graph is checked, not a sample.
    printf("\n== 5. randomized differential vs brute force (4, 8, 16) ==\n");
    prand_state = 12345;
    int trials = 0, edgesChecked = 0;
    for (int t = 0; t < 400; t++) {
        int n = 16 + prand() % 11;
        clearG(); N = n;
        int target = (n * 3) / 2 + prand() % n;        // ~ average degree 3-5
        for (int e = 0; e < target; e++) {
            int a = prand() % n, b = prand() % n;
            if (a != b) addE(a, b);
        }
        for (int u = 0; u < n; u++) {
            u128 c = adj[u] & ~((BIT(u) << 1) - 1);   // v > u only, each edge once
            while (c) {
                int v = ctz(c); c &= c - 1;
                bool fast = badEdge(u, v);
                bool slow = bruteBad(u, v, 16);
                edgesChecked++;
                if (fast != slow) {
                    fails++;
                    printf("  FAIL n=%d edge (%d,%d): badEdge=%d brute=%d\n", n, u, v, fast, slow);
                    if (fails > 5) { printf("  ...stopping\n"); return 1; }
                }
            }
        }
        trials++;
    }
    checks += edgesChecked;
    printf("  pass %d random graphs, %d edges, every edge cross-checked\n", trials, edgesChecked);
    printf("       (brute force expanded %lld path nodes)\n", BF_NODES);

    printf("\n%s  (%d checks, %d failures)\n",
           fails ? "*** FAILURES ***" : "ALL PASSED", checks, fails);
    return fails ? 1 : 0;
}
