// Pruned tree search on the lean lock model (locksim.c). The input is the set of updates on which a bounce draws
// ("skips": each discards one value of the stream). Skips must be at least GAP updates apart (Mario's shortest
// landing-to-landing time seen with a plain bounce plus a swim press is 57).
// Build: cc -O2 -ffp-contract=off -o extracted/locksearch locksearch.c
//   locksearch <start update> <max nodes> [gap=57]
// From an all-duck prefix up to <start>, walks every skip schedule depth-first. A skip is only tried on updates
// where the game itself draws (between two such updates the position of a skip makes no difference). A branch is
// dropped once two Magikoopas are known to miss: a target picked at update >= 9846 that is not a bob-omb cell, or a
// pick made after 10021 (too late to be visible at the event, 10105).
#define LOCKSIM_LIB
#include "locksim.c"
#include <time.h>

static int GAP = 57, START, NEED = 15;   // NEED: Magikoopas that must be in kill position (15 in the real level)
static uint64_t nodes, maxnodes, leaves, hist[17], goodseen[17], pruned, sol;
static int skips[256], best = -1, quiet;

static int bob_at(float x, float y) {
    int c = (int)(x / 16.0f), r = (int)(y / 16.0f + 0.5f);
    for (int i = 0; i < NDOT; i++) if (DOT[i][0] == c && DOT[i][1] == r) return 1;
    return 0;
}

static void dfs(Lock s, int last_skip, unsigned miss, unsigned good, int depth, int decided) {
    for (;;) {
        if (nodes >= maxnodes) return;
        int t = 1 << 30;
        for (int i = 0; i < 16; i++) if (s.m[i].next < t) t = s.m[i].next;
        int p = s.t <= PERIODIC0 ? PERIODIC0 : PERIODIC0 + (s.t - PERIODIC0 + PERIODIC_DT - 1) / PERIODIC_DT * PERIODIC_DT;
        if (p < t) t = p;
        if (t >= EVENT) {
            int k = 0; for (int i = 0; i < 16; i++) k += kill_cell(&s.m[i]);
            leaves++; hist[k]++; sol += k >= NEED;
            if (k > best && !quiet) {
                best = k; printf("best %d at node %llu, skips:", k, (unsigned long long)nodes);
                for (int i = 0; i < depth; i++) printf(" %d", skips[i]);
                printf("\n"); fflush(stdout);
            }
            return;
        }
        s.t = t; nodes++;
        if (t != decided && t >= START && t - last_skip >= GAP && depth < 255) {
            Lock c = s; c.n++; skips[depth] = t;
            dfs(c, t, miss, good, depth + 1, t);
        }
        if (t == p) s.n += 3;
        for (int i = 15; i >= 0; i--) {
            Kameck *a = &s.m[i];
            if (a->next != t) continue;
            int ph = a->phase;
            step_actor(&s, a);
            if (ph == PREPICK) {
                if (t > 10021) miss |= 1u << i;
                else if (t >= 9846 && a->cx >= 816.0f) {
                    Kameck q = *a; land(&q);
                    if (bob_at(q.x, q.y)) { if (!(good >> i & 1)) { good |= 1u << i; goodseen[__builtin_popcount(good)]++; } }
                    else miss |= 1u << i;
                }
            } else if (ph == TELE && a->phase == ATTACK && t >= 9915) {
                if (!bob_at(a->x, a->y) || t > 10090) miss |= 1u << i;
            }
        }
        if (__builtin_popcount(miss) > 16 - NEED) { pruned++; return; }
        s.t = t + 1;
    }
}

static uint64_t prs;
static inline uint64_t prnd(void) { prs ^= prs << 13; prs ^= prs >> 7; prs ^= prs << 17; return prs; }

// locksearch <start> <max nodes> [gap=57] [per-prefix node cap=0: one all-duck prefix] [prefix seed] [cells] [cell seed] [need=15]
// With a cap, each prefix is a random duck pattern up to <start>; the walk below it stops at the cap and the next
// prefix begins. [cells] > 11 adds pretend kill cells (calibration of the search cost; see add_cells).
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: locksearch <start update> <max nodes> [gap] [prefix cap] [prefix seed] [cells] [cell seed]\n"); return 2; }
    init_stream();
    START = atoi(argv[1]); uint64_t total = strtoull(argv[2], 0, 0); if (argc > 3) GAP = atoi(argv[3]);
    uint64_t cap = argc > 4 ? strtoull(argv[4], 0, 0) : 0;
    prs = (argc > 5 ? strtoull(argv[5], 0, 0) : 1) * 0x9E3779B97F4A7C15ull + 7;
    if (argc > 7) add_cells(atoi(argv[6]), strtoull(argv[7], 0, 0));
    if (argc > 8) NEED = atoi(argv[8]);   // calibration: require fewer than 15
    clock_t c0 = clock(); uint64_t prefixes = 0, done = 0, winners = 0;
    quiet = cap != 0;
    while (done < total) {
        uint8_t bits[NBITS]; memset(bits, 1, sizeof bits);
        if (cap) for (int i = 0; i < NBITS; i++) bits[i] = prnd() >> 33 & 1;
        Lock s; lock_init(&s); lock_run(&s, bits, START);
        nodes = 0; maxnodes = cap ? cap : total;
        uint64_t before = sol;
        dfs(s, START - 60, 0, 0, 0, -1);
        winners += sol > before;
        done += nodes; prefixes++;
        if (!cap) break;
    }
    double sec = (double)(clock() - c0) / CLOCKS_PER_SEC;
    printf("cells %d gap %d start %d: %llu nodes over %llu prefixes in %.1f s (%.1f M/s); %llu reached the event; solutions (%d+): %llu under %llu prefixes\n", NDOT, GAP, START,
           (unsigned long long)done, (unsigned long long)prefixes, sec, done / sec / 1e6, (unsigned long long)leaves, NEED, (unsigned long long)sol, (unsigned long long)winners);
    for (int k = 0; k <= 16; k++) if (hist[k]) printf("  %2d in kill position at the event: %llu\n", k, (unsigned long long)hist[k]);
    for (int k = 1; k <= 16; k++) if (goodseen[k]) printf("  branches that got %2d good late picks: %llu\n", k, (unsigned long long)goodseen[k]);
    return 0;
}
