// gpu/locksteer_dump.c: copy of the repo's locksteer.c with one addition, LOCK_DUMP_STATES=<file> (search for it),
// which writes the beam's hand-over states for the GPU frontier. Made by gpu/make_dump_copy.py; do not edit.
// Two-stage search on the lean lock model (locksim.c): steer, then search the last cycle.
//
// Why: the odds that a target pick lands in a bob-omb cell depend on the Magikoopa's counter k at that pick (k = 0:
// 15-19%, k = 2: none), and a Magikoopa must also be in its attack state at the event. Both are slow variables: k
// advances by 2 per cycle and the cycle phase drifts by about 13 updates per cycle. Stage 1 is a beam search over
// bounce-draw schedules that keeps the states whose 16 Magikoopas are best lined up (score()). Stage 2 walks every
// schedule of the last stretch from the best stage-1 states (as locksearch.c does), dropping branches in which two
// Magikoopas can no longer score.
//
// Build: cc -O2 -ffp-contract=off -o extracted/locksteer locksteer.c -lm
//   locksteer <beam width> <handover update> <stage-2 nodes per state> <stage-2 states> [seed] [authority] [smin]
// A bounce draw ("skip") may follow the previous one by any gap that okgap() allows (what Mario can do).
#define LOCKSIM_LIB
#include "locksim.c"
#include <math.h>
#include <time.h>

enum { MAXSK = 200, W = 48 };
typedef struct { Lock s; int last, prev; float sc; uint16_t nsk, sk[MAXSK]; } Node;   // prev: last update with a draw that mattered

static float AUTH = 12.0f, SMIN = -4.5f;
static const float CYCLE = 230.0f;
// Where the final picks should fall. A pick at update tp is surely visible at the event for tp in 9916..10006
// (LOCK_TP_MID, LOCK_TP_HALF: centre and half-width of the penalty-free zone).
static float TP_MID = 9950.0f, TP_HALF = 45.0f;
// log odds that a pick with counter k ends as a kill, given the Magikoopa is visible (model Monte Carlo near the end
// of the stream; k = 8 and 9 include their re-picks)
static float WK[10] = {-1.66f, -2.66f, -9.0f, -2.53f, -3.0f, -2.81f, -2.21f, -3.0f, -2.66f, -2.12f};

static uint8_t GAPOK[512];
static int okgap(int d) { return d >= 512 ? 1 : d < 0 ? 0 : GAPOK[d]; }
static void init_gaps(void) {
    // one landing-to-landing time Mario can make with a single swim press (measured, see AGENTS.md), and sums of them
    // (landings in between are ducked)
    uint8_t one[512] = {0};
    static const int ONE[] = {57,58,59,60,61,62,64,65,66,67,69,70,71,73,75,76,77,78,79,80,81,82,84,85,86,87,89,90};
    for (size_t i = 0; i < sizeof ONE / sizeof *ONE; i++) one[ONE[i]] = 1;
    memcpy(GAPOK, one, sizeof one);
    for (int rep = 0; rep < 8; rep++)
        for (int a = 511; a >= 0; a--) if (!GAPOK[a]) for (int b = 57; b <= 90 && b <= a; b++) if (one[b] && GAPOK[a - b]) { GAPOK[a] = 1; break; }
}

static int bob_at(float x, float y) { return kill_pos(x, y); }
static inline float lg(float p) { return p <= 0.0f ? -1e9f : p >= 1.0f ? 0.0f : logf(p); }
static inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

// How well one Magikoopa is placed to be killed at the event: 0 = certain, about -1.7 = lined up for a k = 0 pick,
// very negative = cannot be.
static float score1x(const Kameck *a, int *rem) {
    float best = -1e9f, cur = -1e9f; int base, bestrem = 0;
    float le = a->y < 40.0f ? 27.0f : 0.0f;       // under water: slower attack
    float tp0; int k0, j0 = 0;
    switch (a->phase) {
    case PREPICK: base = 0; if (bob_at(a->x, a->y) && a->enter <= EVENT - 5) cur = a->next > EVENT ? 0.0f : -1e9f; tp0 = (float)a->next; k0 = a->k; break;
    case POST: base = 1;    if (bob_at(a->x, a->y) && a->enter <= EVENT - 5) cur = lg(clamp01((a->next + 60 - EVENT) / 30.0f)); tp0 = a->next + 45.5f; k0 = a->k; break;
    case SHOT: base = 2;    if (bob_at(a->x, a->y) && a->enter <= EVENT - 5) cur = lg(clamp01((a->next + (le > 0 ? 46 : 30) + 60 - EVENT) / 30.0f));
                  tp0 = a->next + (le > 0 ? 46 : 30) + 45.5f; k0 = a->k; break;
    case ATTACK: base = 3;  if (bob_at(a->x, a->y) && a->next <= EVENT - 5) cur = lg(clamp01((169.0f + le - (EVENT - a->next)) / 58.0f));
                  tp0 = a->next + 140.0f + le; k0 = a->k; break;
    default: {    // HIDE or TELE: the pick is made, the teleport is still to come
        float enter = a->phase == TELE ? a->next + 10.0f : a->next + 76.5f;
        int rej = a->cx < 816.0f;
        if (!rej) {
            Kameck q = *a; land(&q);
            if (bob_at(q.x, q.y) && enter <= EVENT - 5) cur = lg(clamp01((169.0f + (q.y < 40.0f ? 27.0f : 0.0f) - (EVENT - enter)) / 58.0f));
        } else if (enter <= EVENT - 5) cur = WK[a->k] + lg(clamp01((169.0f - (EVENT - enter)) / 58.0f));
        tp0 = enter + 143.5f; k0 = a->k + 1 + rej; j0 = 1; base = (a->phase == TELE ? 7 : 8) + 4 * rej; break;
    } }
    if (cur > best) best = cur;                                   // (bestrem stays 0: its final pick is already made)
    for (int j = 0; j < 60; j++) {
        float tp = tp0 + j * CYCLE;
        if (tp > 10021.0f) break;
        int k = (k0 + 2 * j) % 10;
        float d = fabsf(tp - TP_MID) - TP_HALF, s = WK[k];
        if (k == 0 && j + j0 >= 1) s -= 0.29f;                 // the k = 8 pick before it is rejected one time in four
        if (d > 0) { float r = d / (AUTH * (j + j0 + 1)); s -= 2.0f * r * r; }
        if (s > best) { best = s; bestrem = base + 12 * j; }
    }
    if (rem) *rem = bestrem;
    return best;
}
static inline float score1(const Kameck *a) { return score1x(a, 0); }
// Stage-2 test: can this Magikoopa still be killed on the k = 0 track? Exact bounds on when its coming picks can
// happen (each timer's range), so a "no" is final unless a re-pick changes its counter.
static int feasible0(const Kameck *a) {
    float le = a->y < 40.0f ? 27.0f : 0.0f;
    int lo, hi, k0;
    switch (a->phase) {
    case PREPICK: if (bob_at(a->x, a->y) && a->enter <= EVENT - 5 && a->next > EVENT) return 1; lo = hi = a->next; k0 = a->k; break;
    case POST:    if (bob_at(a->x, a->y) && a->enter <= EVENT - 5 && a->next + 60 > EVENT) return 1; lo = a->next + 31; hi = a->next + 60; k0 = a->k; break;
    case SHOT:  { int sd = le > 0 ? 46 : 30; if (bob_at(a->x, a->y) && a->enter <= EVENT - 5 && a->next + sd + 60 > EVENT) return 1;
                  lo = a->next + sd + 31; hi = a->next + sd + 60; k0 = a->k; break; }
    case ATTACK:  if (bob_at(a->x, a->y) && a->next <= EVENT - 5 && a->next + 169 + (int)le > EVENT) return 1;
                  lo = a->next + 111 + (int)le; hi = a->next + 169 + (int)le; k0 = a->k; break;
    default: {
        int elo = a->phase == TELE ? a->next + 10 : a->next + 69, ehi = a->phase == TELE ? a->next + 10 : a->next + 84;
        int rej = a->cx < 816.0f;
        if (!rej) { Kameck q = *a; land(&q); if (bob_at(q.x, q.y) && elo <= EVENT - 5 && ehi + 196 > EVENT) return 1; }
        else if (a->k == 0 && elo <= EVENT - 5 && ehi + 196 > EVENT) return 1;      // the re-pick itself is a k = 0 pick
        lo = elo + 111; hi = ehi + 196; k0 = a->k + 1 + rej; break;
    } }
    for (int j = 0; j < 8; j++) {
        if (lo > 10021) break;
        if ((k0 + 2 * j) % 10 == 0 && hi >= 9820) return 1;
        lo += 190; hi += 317;
    }
    return 0;
}
static int HARD = 0;
// The stream is fixed, so how often a k = 0 pick hits depends on which stretch of it the final picks read. G0[m] = 1
// if a k = 0 pick starting at stream index m lands in a bob-omb cell; dens() is the share over 160 indices.
static int G0C[NSTREAM + 1];
static float NW = 16.0f;       // weight of the stream-position term in the steering score
static void init_g0(void) {
    for (int m = 0; m + 4 < NSTREAM; m++) {
        Lock s; s.n = m; Kameck a; a.k = 0; a.x = a.y = 0; uint32_t v = R[s.n++]; pick(&s, &a, v, 0);
        G0C[m + 1] = G0C[m] + (land(&a) && bob_at(a.x, a.y));
    }
}
static inline float dens(int n) { if (n < 80) n = 80; if (n + 80 >= NSTREAM - 8) n = NSTREAM - 90; return (G0C[n + 80] - G0C[n - 80]) / 160.0f; }
// Hit share of k = 0 picks by stream position (window 120, centres 7960..8440 in steps of 20; from the stream itself).
// The projection assumes bounce draws keep coming at the usual rate RHO, so taking one now or later scores the same.
static float RHO = 0.0117f, NOFF = 0.0f;   // NOFF: correction to the projected stream position (calibrated)
static float TGT = 8160.0f;                   // where the smoothed share stops rising (LOCK_TARGET_N)
static inline float dens_tab(float n) {       // smoothed and made non-decreasing up to TGT, falling slowly after it
    float X[] = {7000, 8000, TGT, TGT + 12, TGT + 120, 12000}, Y[] = {0.08f, 0.12f, 0.185f, 0.185f, 0.12f, 0.12f};
    for (int i = 0; i < 5; i++) if (n <= X[i + 1]) return Y[i] + (Y[i + 1] - Y[i]) * (n - X[i]) / (X[i + 1] - X[i]);
    return 0.12f;
}
static inline float stream_term(const Lock *s, int remsum) {
    // about where the final picks will read: draws so far, plus what each Magikoopa still draws before its planned
    // final pick (half of that on average falls before any one pick), plus bounce and periodic draws to come
    float n = s->n + remsum + (RHO + 0.016f) * (TP_MID - s->t) + NOFF;
    return NW * (logf(dens_tab(n)) - logf(0.16f));
}
// sum of the best 15 plus W16 times the worst (floored at -8): W16 = 0 lets one Magikoopa be given up for free,
// larger values pay for lining up all 16; *bad = how many score below SMIN
static float W16 = 0.0f;
static float score(const Lock *s, int *bad) {
    float sum = 0, worst = 1e9f; int nb = 0, remsum = 0;
    for (int i = 0; i < 16; i++) {
        int rem; float v = score1x(&s->m[i], &rem); remsum += rem;
        nb += v < SMIN; if (v < -50.0f) v = -50.0f; sum += v; if (v < worst) worst = v;
    }
    if (bad) *bad = nb;
    return sum - worst + W16 * (worst < -8.0f ? -8.0f : worst) + stream_term(s, remsum);
}

// next update on which the game draws (or `until`)
static inline int next_event(const Lock *s) {
    int t = 1 << 30;
    for (int i = 0; i < 16; i++) if (s->m[i].next < t) t = s->m[i].next;
    int p = s->t <= PERIODIC0 ? PERIODIC0 : PERIODIC0 + (s->t - PERIODIC0 + PERIODIC_DT - 1) / PERIODIC_DT * PERIODIC_DT;
    return p < t ? p : t;
}
static inline void do_frame(Lock *s, int t) {
    s->t = t;
    if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s->n += 3;
    for (int i = 15; i >= 0; i--) if (s->m[i].next == t) step_actor(s, &s->m[i]);
    s->t = t + 1;
}
static void run_to(Lock *s, int until) {
    for (;;) { int t = next_event(s); if (t >= until) { s->t = until; return; } do_frame(s, t); }
}
// Does any draw made on update t matter? Shot angles, the pick made right after a teleport and the periodic three
// draws are never used, so a bounce draw just before them equals one just after.
static inline int relevant(const Lock *s, int t) {
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &s->m[i];
        if (a->next == t && (a->phase == ATTACK || a->phase == POST || a->phase == PREPICK || a->phase == HIDE || (a->phase == TELE && a->cx < 816.0f))) return 1;
    }
    return 0;
}
// the latest update in (after, t] on which a draw may follow the previous one at `last`; 0 if none
// LOCK_DUCK_ONLY=1: hand-playable inputs only. Mario bounces plainly, one contact every 60 updates, and the only
// choice is to duck or not: a bounce draw can fall only on updates 563, 623, 683, ... (BOUNCE0 + 60k).
static int DUCK_ONLY = 0;
static inline int skip_slot(int last, int after, int t) {
    if (DUCK_ONLY) {
        for (int f = t; f > after; f--) if (f > last && f >= BOUNCE0 && (f - BOUNCE0) % BOUNCE_DT == 0) return f;
        return 0;
    }
    for (int f = t; f > after; f--) if (okgap(f - last)) return f;
    return 0;
}

// ---- stage 1: beam ----
typedef void (*ChildFn)(const Node *child, void *ctx);
static void expand(const Node *par, int until, ChildFn fn, void *ctx) {
    Node cur = *par; int prev = cur.prev;
    for (;;) {
        int t = next_event(&cur.s);
        if (t >= until) break;
        int rel = relevant(&cur.s, t);
        int f = rel ? skip_slot(cur.last, prev, t) : 0;
        if (f && cur.nsk < MAXSK) {
            Node c = cur; c.s.n++; c.last = f; c.sk[c.nsk++] = (uint16_t)f; c.prev = t;
            do_frame(&c.s, t);
            for (;;) { int u = next_event(&c.s); if (u >= until) { c.s.t = until; break; } if (relevant(&c.s, u)) c.prev = u; do_frame(&c.s, u); }
            c.sc = score(&c.s, 0); fn(&c, ctx);
        }
        do_frame(&cur.s, t); if (rel) prev = t;
    }
    cur.s.t = until; cur.prev = prev; cur.sc = score(&cur.s, 0); fn(&cur, ctx);
}
static float *scs; static size_t nsc;
static inline uint64_t state_key(const Lock *s, int t, int last, int prev, unsigned miss, unsigned badm);
// Per-stage duplicate filter for the beam (same idea as stage 2's table): functionally identical children are counted
// and kept once. Direct-mapped and always replaced, so a few duplicates can slip through.
static uint64_t *DD[2], DDMASK, dd_salt, dd_dups;
static inline int dd_seen(int pass, const Node *c) {
    if (!DD[pass]) return 0;
    uint64_t key = (state_key(&c->s, c->s.t, c->last, c->prev, 0, 0) ^ dd_salt) | 1, *slot = &DD[pass][(key >> 1) & DDMASK];
    if (*slot == key) { dd_dups += pass; return 1; }
    *slot = key; return 0;
}
static uint64_t SEED = 1;
static float JITTER = 2e-3f;     // LOCK_JITTER: size of the seed-dependent noise added to scores when choosing which states to keep
static inline float jitter(const Node *c) {      // tiny seed-dependent tie-breaker, the same in both passes
    uint64_t h = (uint64_t)c->s.n * 0x9E3779B97F4A7C15ull ^ (uint64_t)c->last * 0xC2B2AE3D27D4EB4Full ^ (uint64_t)c->nsk * 0x165667B19E3779F9ull ^ SEED * 0xD6E8FEB86659FD93ull;
    h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32;
    return (float)(h & 0xffff) * (JITTER / 65536.0f);
}
static void cb_score(const Node *c, void *ctx) { (void)ctx; if (!dd_seen(0, c)) scs[nsc++] = c->sc + jitter(c); }
typedef struct { Node *out; size_t n, cap; float thr; } Keep;
static void cb_keep(const Node *c, void *ctx) { Keep *k = ctx; if (c->sc + jitter(c) >= k->thr && k->n < k->cap && !dd_seen(1, c)) k->out[k->n++] = *c; }
static int cmpf(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? 1 : x > y ? -1 : 0; }
static int cmpn(const void *a, const void *b) { float x = ((const Node *)a)->sc, y = ((const Node *)b)->sc; return x < y ? 1 : x > y ? -1 : 0; }

// ---- stage 2: walk ----
static int kills_for(const uint16_t *sk, int n);
static uint64_t nodes, maxnodes, sols, leaves, hist[17], lockhist[17];
static uint64_t st_pick[2], st_pick_k[10][2], st_haz[2], st_drop_miss, st_drop_soft, st_late, st_tele_bad, st_n[2];
static double st_nsum;
static uint64_t st_enter[4], st_dropL_miss[17], st_dropL_soft[17], st_spread[8], st_gap[64], st_first[64], st_ord[17];
static void note_lock(const Lock *s) { int n = 0; for (int i = 0; i < 16; i++) n += score1(&s->m[i]) > -0.7f; lockhist[n]++; }
static int walk_sk[MAXSK], walk_n0;
static const Node *walk_root;
static void report(const Lock *s, int depth, int k) {
    printf("SOLUTION %d kills, draws on:", k);
    uint16_t all[2 * MAXSK]; int n = 0;
    for (int i = 0; i < walk_root->nsk; i++) all[n++] = walk_root->sk[i];
    for (int i = 0; i < depth; i++) all[n++] = (uint16_t)walk_sk[i];
    for (int i = 0; i < n; i++) printf(" %d", all[i]);
    int strict = 0; for (int i = 0; i < 16; i++) { const Kameck *q = &s->m[i]; strict += (q->phase == SHOT || q->phase == POST || q->phase == PREPICK) && q->enter <= EVENT - 5 && !(q->phase == PREPICK && q->next <= EVENT) && strict_pos(q->x, q->y); }
    printf("\n  re-simulated from the start: %d kills; %d of them in a bob-omb's own cell\n", kills_for(all, n), strict); fflush(stdout);
}
static int lockcount(const Lock *s) { int n = 0; for (int i = 0; i < 16; i++) n += score1(&s->m[i]) > -0.7f; return n; }
// Duplicate detection for stage 2. Two branches whose states differ only in things that cannot matter any more (where
// exactly a Magikoopa stands, beyond "bob-omb cell or not" and "under water or not"; a picked target, beyond rejected
// / bob-omb cell / under water) have the same future, so only the first is walked. A direct-mapped table of 64-bit
// keys, always replaced (a lost entry only costs repeated work).
static uint64_t *TT, TTMASK, tt_hit, tt_probe;
static inline uint64_t state_key(const Lock *s, int t, int last, int prev, unsigned miss, unsigned badm) {
    uint64_t h = 0x9E3779B97F4A7C15ull;
#define MIXK(v) do { h ^= (uint64_t)(v); h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 31; } while (0)
    int g = t - last, pg = t - prev;
    MIXK(s->n); MIXK(t); MIXK(g > 511 ? 511 : g); MIXK(pg > 120 ? 120 : pg); MIXK(miss | (uint64_t)badm << 16);
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &s->m[i];
        unsigned c = a->phase | (unsigned)a->k << 3 | (unsigned)(a->y < 40.0f) << 7 | (unsigned)bob_at(a->x, a->y) << 8 | (unsigned)(a->enter > EVENT - 5) << 9;
        if (a->phase == HIDE || a->phase == TELE) {
            if (a->cx < 816.0f) c |= 1u << 10;
            else { Kameck q = *a; land(&q); c |= (unsigned)(q.y < 40.0f) << 11 | (unsigned)bob_at(q.x, q.y) << 12; }
        }
        MIXK(c | (uint64_t)(uint32_t)a->next << 16);
    }
#undef MIXK
    return h | 1;
}
static void walk(Lock s, int last, unsigned miss, int depth, int decided, int prev, int entered, unsigned badm, int lastpick, int npick) {
    for (;;) {
        if (nodes >= maxnodes) return;
        int t = next_event(&s);
        if (t >= EVENT) {
            int k = 0; for (int i = 0; i < 16; i++) k += kill_cell(&s.m[i]);
            leaves++; hist[k]++;
            if (k >= 15) { sols++; if (sols <= 20) report(&s, depth, k); }
            return;
        }
        nodes++;
        int rel = relevant(&s, t);
        if (rel && TT) {
            uint64_t key = state_key(&s, t, last, prev, miss, badm), *slot = &TT[(key >> 1) & TTMASK];
            tt_probe++;
            if (*slot == key) { tt_hit++; return; }
            *slot = key;
        }
        if (rel && t != decided && depth < MAXSK) {
            int f = skip_slot(last, prev, t);
            if (f) { Lock c = s; c.n++; walk_sk[depth] = f; walk(c, f, miss, depth + 1, t, prev, entered, badm, lastpick, npick); }
        }
        unsigned stepped = 0;
        s.t = t;
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s.n += 3;
        for (int i = 15; i >= 0; i--) {
            Kameck *a = &s.m[i];
            if (a->next != t) continue;
            int ph = a->phase;
            step_actor(&s, a);
            stepped |= 1u << i;
            if (ph == PREPICK) {
                if (a->ku == 8) st_haz[a->cx < 816.0f]++;
                if (t > 10021) { miss |= 1u << i; st_late++; }
                else if (t >= 9846 && a->cx >= 816.0f) {
                    Kameck q = *a; land(&q); int g = bob_at(q.x, q.y);
                    if (!entered) {     // first final pick on this branch: how many Magikoopas are off the k = 0 track?
                        entered = 1; int off = 0; for (int q = 0; q < 16; q++) off += score1(&s.m[q]) < SMIN && q != i; st_enter[off > 3 ? 3 : off]++;
                        float lo = 1e9f, hi = -1e9f;
                        for (int q = 0; q < 16; q++) { const Kameck *b = &s.m[q]; float tp = b->phase == PREPICK ? b->next : b->phase == POST ? b->next + 45.5f : b->phase == SHOT ? b->next + 76.0f : b->phase == HIDE ? (float)b->tp : -1; if (tp < 0 || q == i) continue; if (tp < lo) lo = tp; if (tp > hi) hi = tp; }
                        int sp = (int)((hi - t) / 25.0f); st_spread[sp < 0 ? 0 : sp > 7 ? 7 : sp]++;
                    }
                    { int m0 = s.n - 4;      // stream index this pick started at
                      if (lastpick < 0) { int b = (m0 - 8000) / 8; st_first[b < 0 ? 0 : b > 63 ? 63 : b]++; }
                      else { int gp = m0 - lastpick; st_gap[gp < 0 ? 0 : gp > 63 ? 63 : gp]++; }
                      lastpick = m0; if (npick < 16) st_ord[npick]++; npick++; }
                    st_pick[g]++; st_pick_k[a->ku][g]++; if (a->ku == 0) { st_nsum += s.n; st_n[0]++; }
                    if (!g) miss |= 1u << i;
                }
            } else if (ph == TELE && a->phase == ATTACK && t >= 9915) {
                if (!bob_at(a->x, a->y) || t > 10090) { if (!(miss >> i & 1)) st_tele_bad++; miss |= 1u << i; }
            }
        }
        s.t = t + 1; if (rel) prev = t;
        if (__builtin_popcount(miss) >= 2) { st_drop_miss++; st_dropL_miss[lockcount(&s)]++; note_lock(&s); return; }
        if (stepped) {
            if (HARD) { for (int i = 0; i < 16; i++) if (stepped >> i & 1) { if (feasible0(&s.m[i])) badm &= ~(1u << i); else badm |= 1u << i; } }
            else { for (int i = 0; i < 16; i++) if (stepped >> i & 1) { if (score1(&s.m[i]) < SMIN) badm |= 1u << i; else badm &= ~(1u << i); } }
            if (__builtin_popcount(badm) >= 2) { st_drop_soft++; st_dropL_soft[lockcount(&s)]++; note_lock(&s); return; }
        }
    }
}

static int kills_for(const uint16_t *sk, int n) {      // independent re-simulation of a schedule, update by update
    Lock s; lock_init(&s); int j = 0;
    for (; s.t < EVENT; s.t++) {
        int t = s.t;
        if (j < n && sk[j] == t) { s.n++; j++; }
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s.n += 3;
        for (int i = 15; i >= 0; i--) if (s.m[i].next == t) step_actor(&s, &s.m[i]);
    }
    int k = 0; for (int i = 0; i < 16; i++) k += kill_cell(&s.m[i]);
    return k;
}

int main(int argc, char **argv) {
    if (argc < 5) { fprintf(stderr, "usage: locksteer <beam width> <handover update> <stage-2 nodes per state> <stage-2 states> [seed] [authority] [smin] [non-zero penalty] [parts] [part] [w16] [hard] [stream weight] [rho] [table bits]\n"); return 2; }
    init_stream(); init_gaps();
    if (getenv("LOCK_TARGET_N")) TGT = (float)atof(getenv("LOCK_TARGET_N"));
    if (getenv("LOCK_DUCK_ONLY")) DUCK_ONLY = atoi(getenv("LOCK_DUCK_ONLY"));
    if (getenv("LOCK_JITTER")) JITTER = (float)atof(getenv("LOCK_JITTER"));
    if (getenv("LOCK_TP_MID")) TP_MID = (float)atof(getenv("LOCK_TP_MID"));
    if (getenv("LOCK_TP_HALF")) TP_HALF = (float)atof(getenv("LOCK_TP_HALF"));
    if (getenv("LOCK_KILL_EXT")) KILL_EXT = atoi(getenv("LOCK_KILL_EXT"));   // 1: the wider kill zone (see locksim.c)
    if (getenv("LOCK_EXTRA_CELLS")) {       // calibration only: pretend more cells kill, e.g. "58:5,59:9"
        const char *e = getenv("LOCK_EXTRA_CELLS"); int c, r, used;
        while (sscanf(e, "%d:%d%n", &c, &r, &used) == 2) { DOT[NDOT][0] = (uint8_t)c; DOT[NDOT][1] = (uint8_t)r; NDOT++; e += used; if (*e == ',') e++; }
        fprintf(stderr, "CALIBRATION: %d kill cells\n", NDOT);
    }
    init_g0();
    size_t N = strtoull(argv[1], 0, 0); int hand = atoi(argv[2]); uint64_t cap = strtoull(argv[3], 0, 0); size_t nstate = strtoull(argv[4], 0, 0);
    uint64_t seed = argc > 5 ? strtoull(argv[5], 0, 0) : 1; SEED = seed;
    if (argc > 6) AUTH = (float)atof(argv[6]);
    if (argc > 7) SMIN = (float)atof(argv[7]);
    if (argc > 8) for (int k = 1; k < 10; k++) WK[k] -= (float)atof(argv[8]);   // extra penalty on every counter value but 0
    if (argc > 11) W16 = (float)atof(argv[11]);
    if (argc > 12) HARD = atoi(argv[12]);
    if (argc > 13) NW = (float)atof(argv[13]);
    { int bits = argc > 15 ? atoi(argv[15]) : 25;       // duplicate table: 2^bits entries of 8 bytes (0 = off)
      if (bits) { TT = calloc((size_t)1 << bits, sizeof *TT); TTMASK = ((uint64_t)1 << bits) - 1; } }
    if (argc > 14) RHO = (float)atof(argv[14]);   // 1: stage 2 drops a branch only when two Magikoopas cannot make the k = 0 track; 0: by score < smin
    // LOCK_WIDE_N / LOCK_WIDE_T: from update LOCK_WIDE_T on, keep up to LOCK_WIDE_N states instead of <beam width>
    size_t Nwide = getenv("LOCK_WIDE_N") ? strtoull(getenv("LOCK_WIDE_N"), 0, 0) : N; int wideT = getenv("LOCK_WIDE_T") ? atoi(getenv("LOCK_WIDE_T")) : 1 << 30;
    size_t Nnarrow = N; if (Nwide > N) N = Nwide;
    Node *A = malloc(N * sizeof *A), *B = malloc(N * sizeof *B);
    if (!A || !B) { fprintf(stderr, "out of memory\n"); return 1; }
    { int b = 22; while (((size_t)1 << b) < N * 32 && b < 28) b++; DDMASK = ((uint64_t)1 << b) - 1; DD[0] = calloc((size_t)1 << b, 8); DD[1] = calloc((size_t)1 << b, 8); }
    scs = malloc(N * 24 * sizeof *scs);
    size_t Nmax = N;
    // roots: the first landing (update 562) draws on 563 or is ducked; a seed above 1 adds a random early pattern
    size_t na = 0;
    for (int first = 0; first < 2; first++) {
        Node r; memset(&r, 0, sizeof r); lock_init(&r.s); run_to(&r.s, 563);
        r.last = 563; r.prev = 563;
        if (first) { r.s.n++; r.sk[r.nsk++] = 563; }
        do_frame(&r.s, 563); run_to(&r.s, 564);
        A[na++] = r;
    }
    clock_t c0 = clock();
    for (int T = 564; T < hand; T += W) {
        int until = T + W < hand ? T + W : hand;
        nsc = 0; dd_salt = (uint64_t)T * 0xD1B54A32D192ED03ull;
        for (size_t i = 0; i < na; i++) expand(&A[i], until, cb_score, 0);
        N = T + W > wideT ? Nmax : Nnarrow;
        float thr = -1e30f;
        if (nsc > N) {
            qsort(scs, nsc, sizeof *scs, cmpf); thr = scs[N - 1];
        }
        Keep k = {B, 0, N, thr};
        for (size_t i = 0; i < na; i++) expand(&A[i], until, cb_keep, &k);
        Node *tmp = A; A = B; B = tmp; na = k.n;
        if (((T - 564) / W) % 20 == 0 || until == hand) {
            float bestsc = -1e30f; for (size_t i = 0; i < na; i++) if (A[i].sc > bestsc) bestsc = A[i].sc;
            size_t c1 = 0, c3 = 0, c6 = 0; for (size_t i = 0; i < na; i++) { c1 += A[i].sc >= bestsc - 1.0f; c3 += A[i].sc >= bestsc - 3.0f; c6 += A[i].sc >= bestsc - 6.0f; }
            fprintf(stderr, "update %5d: %zu states, %zu children, best score %.2f, cut %.2f; within 1/3/6 of best: %zu %zu %zu (%.0f s)\n", until, na, nsc, bestsc, thr, c1, c3, c6, (double)(clock() - c0) / CLOCKS_PER_SEC);
        }
    }
    qsort(A, na, sizeof *A, cmpn);
    printf("stage 1 kept only functionally distinct states (%llu duplicates dropped)\n", (unsigned long long)dd_dups);
    printf("stage 1 done at update %d: %zu states, scores %.2f (best) %.2f (median) %.2f (last); %.0f s\n", hand, na, A[0].sc, A[na / 2].sc, A[na - 1].sc, (double)(clock() - c0) / CLOCKS_PER_SEC);
    { const Lock *s = &A[0].s; int rs_ = 0, r_; for (int i = 0; i < 16; i++) { score1x(&s->m[i], &r_); rs_ += r_; } float n = s->n + rs_ + (RHO + 0.016f) * (TP_MID - s->t) + NOFF; printf("best state: %d bounce draws so far, final picks expected near stream index %.0f (hit share there %.3f)\n", A[0].nsk, n, dens_tab(n)); }
    { const Lock *s = &A[0].s; printf("best state:"); for (int i = 0; i < 16; i++) printf(" %d:%s/k%d/%.1f", i, PHASE[s->m[i].phase], s->m[i].k, score1(&s->m[i])); printf("\n"); }
    if (getenv("LOCK_DUMP_KEYS")) {     // functional keys of the handed-over states, to compare seeds
        FILE *f = fopen(getenv("LOCK_DUMP_KEYS"), "wb");
        for (size_t i = 0; i < na; i++) { uint64_t k = state_key(&A[i].s, A[i].s.t, A[i].last, A[i].prev, 0, 0); fwrite(&k, 8, 1, f); }
        fclose(f);
    }
    if (getenv("LOCK_DUMP_STATES")) {   // gpu/: hand the beam's states, with their histories, to the GPU frontier.
        // Per state: the Node, then what this program computes for it (key, score, each Magikoopa's score1), so the
        // GPU port of state_key() and score() can be checked against these values.
        FILE *f = fopen(getenv("LOCK_DUMP_STATES"), "wb");
        struct { char magic[8]; uint32_t count, hand, node_size, duck_only; float auth, smin, tp_mid, tp_half, nw, rho, noff, tgt, w16, wk[10]; int32_t kill_ext, ndot; uint8_t dot[200][2]; } h;
        memset(&h, 0, sizeof h); memcpy(h.magic, "LOCKDMP1", 8);
        h.count = (uint32_t)na; h.hand = (uint32_t)hand; h.node_size = (uint32_t)sizeof(Node); h.duck_only = (uint32_t)DUCK_ONLY;
        h.auth = AUTH; h.smin = SMIN; h.tp_mid = TP_MID; h.tp_half = TP_HALF; h.nw = NW; h.rho = RHO; h.noff = NOFF; h.tgt = TGT; h.w16 = W16;
        for (int k = 0; k < 10; k++) h.wk[k] = WK[k];
        h.kill_ext = KILL_EXT; h.ndot = NDOT; memcpy(h.dot, DOT, sizeof h.dot);
        fwrite(&h, sizeof h, 1, f);
        for (size_t i = 0; i < na; i++) {
            struct { uint64_t key; float sc; float s1[16]; uint32_t pad; } x; memset(&x, 0, sizeof x);
            x.key = state_key(&A[i].s, A[i].s.t, A[i].last, A[i].prev, 0, 0); x.sc = score(&A[i].s, 0);
            for (int q = 0; q < 16; q++) x.s1[q] = score1(&A[i].s.m[q]);
            fwrite(&A[i], sizeof(Node), 1, f); fwrite(&x, sizeof x, 1, f);
        }
        fclose(f);
        fprintf(stderr, "dumped %zu states at update %d to %s\n", na, hand, getenv("LOCK_DUMP_STATES"));
    }
    printf("PLAN (best state's bounce draws so far):"); for (int i = 0; i < A[0].nsk; i++) printf(" %d", A[0].sk[i]); printf("\n");
    fflush(stdout);
    uint64_t total = 0; clock_t c1 = clock();
    int parts = argc > 9 ? atoi(argv[9]) : 1, part = argc > 10 ? atoi(argv[10]) : 0;   // run states i with i % parts == part

    size_t done = 0;
    for (size_t i = 0; i < na && i < nstate; i++) {
        if ((int)(i % (size_t)parts) != part) continue;
        nodes = 0; maxnodes = cap; walk_root = &A[i]; walk_n0 = A[i].nsk;
        uint64_t before = sols;
        unsigned bm = 0; for (int q = 0; q < 16; q++) if (HARD ? !feasible0(&A[i].s.m[q]) : score1(&A[i].s.m[q]) < SMIN) bm |= 1u << q;
        walk(A[i].s, A[i].last, 0, 0, -1, A[i].prev, 0, bm, -1, 0);
        if (sols >= 3 && !getenv("LOCK_NO_STOP")) break;
        total += nodes; done++;
        if (sols > before) { printf("  (state %zu, score %.2f: %llu solutions so far)\n", i, A[i].sc, (unsigned long long)sols); fflush(stdout); }
        if (done % 20 == 0) {
            int top = 16; while (top > 0 && !lockhist[top]) top--;
            fprintf(stderr, "stage 2: %zu states, %.2e nodes, %.0f s, most locked in %d (%llu branches), one fewer %llu, solutions %llu\n", done, (double)total,
                    (double)(clock() - c1) / CLOCKS_PER_SEC, top, (unsigned long long)lockhist[top], (unsigned long long)(top ? lockhist[top - 1] : 0), (unsigned long long)sols);
        }
    }
    double sec = (double)(clock() - c1) / CLOCKS_PER_SEC;
    printf("stage 2: %llu nodes over %zu states in %.0f s; %llu reached the event; solutions %llu\n", (unsigned long long)total, na < nstate ? na : nstate, sec,
           (unsigned long long)leaves, (unsigned long long)sols);
    for (int k = 0; k <= 16; k++) if (hist[k]) printf("  %2d in kill position at the event: %llu\n", k, (unsigned long long)hist[k]);
    for (int k = 0; k <= 16; k++) if (lockhist[k]) printf("  dropped branches with %2d Magikoopas already locked in: %llu\n", k, (unsigned long long)lockhist[k]);
    printf("  duplicate table: %llu probes, %llu duplicates skipped\n", (unsigned long long)tt_probe, (unsigned long long)tt_hit);
    printf("  drops: %llu by two missed picks, %llu by the score test; late picks %llu, bad landings %llu\n", (unsigned long long)st_drop_miss, (unsigned long long)st_drop_soft, (unsigned long long)st_late, (unsigned long long)st_tele_bad);
    printf("  k=8 picks: %llu accepted, %llu rejected; final picks: %llu good, %llu bad\n", (unsigned long long)st_haz[0], (unsigned long long)st_haz[1], (unsigned long long)st_pick[1], (unsigned long long)st_pick[0]);
    for (int k = 0; k < 10; k++) if (st_pick_k[k][0] + st_pick_k[k][1]) printf("    final picks with k=%d: %llu good, %llu bad\n", k, (unsigned long long)st_pick_k[k][1], (unsigned long long)st_pick_k[k][0]);
    if (st_n[0]) printf("  mean stream index of final k=0 picks: %.0f\n", st_nsum / st_n[0]);
    printf("  first final pick starts at stream index (bins of 8 from 8000):"); for (int i = 0; i < 64; i++) if (st_first[i]) printf(" %d:%llu", 8000 + 8 * i, (unsigned long long)st_first[i]); printf("\n");
    printf("  gap in stream index between consecutive final picks:"); for (int i = 0; i < 64; i++) if (st_gap[i]) printf(" %d:%llu", i, (unsigned long long)st_gap[i]); printf("\n");
    printf("  branches entering the final-pick stage with 0/1/2/3+ others off track: %llu %llu %llu %llu\n", (unsigned long long)st_enter[0], (unsigned long long)st_enter[1], (unsigned long long)st_enter[2], (unsigned long long)st_enter[3]);
    printf("  spread of the remaining final picks after the first (25-update bins):"); for (int i = 0; i < 8; i++) printf(" %llu", (unsigned long long)st_spread[i]); printf("\n");
    for (int k = 0; k <= 16; k++) if (st_dropL_miss[k] + st_dropL_soft[k]) printf("    drops at %2d locked: %llu missed picks, %llu score test\n", k, (unsigned long long)st_dropL_miss[k], (unsigned long long)st_dropL_soft[k]);
    return 0;
}
