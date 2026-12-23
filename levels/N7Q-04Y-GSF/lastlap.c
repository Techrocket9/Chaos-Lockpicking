// The lock's last lap, sampled exactly around real states (duck-or-not input, bounces 60 updates apart).
// Build: cc -O2 -ffp-contract=off -o extracted/lastlap lastlap.c
//
// A "base" is a real 160-bounce duck string (1 = duck). It is run to update T (default 9600), which is before any
// Magikoopa's final lap starts. From that state every pattern of the remaining bounces that can matter (those at
// updates T..10043; the one at 10103 cannot) is walked, and the Magikoopas that die at the event are counted with
// the extended kill rule of locksim.c. Variants of the state at T stand in for other real states with the same slow
// variables (who is on the k = 0 track, roughly when each one picks):
//   timers: each Magikoopa's next-event time moved by a few updates (it is that much earlier or later in its cycle)
//   stream: the stream position moved by a few values (as if a few more or fewer bounces had drawn earlier)
//
//   lastlap check  <bases>                       each base as it is: its own kills, the best of its 2^n endings
//   lastlap jitter <bases> <J> <reps> <seed> [G] every timer moved by a uniform -J..J, stream by a uniform -G..G
//   lastlap nudge  <bases> <D>                   one timer at a time moved by -D..D
//   lastlap pairs  <bases> <D>                   two timers at a time, each by -D..D
//   lastlap ladder <from> <to>                   what a target pick starting at each stream index does, for k = 0..9:
//                                                # lands in a bob-omb's cell, + in the wider kill zone only, . elsewhere,
//                                                x rejected (left of the grid)
//   lastlap climb  <bases> <J> <steps> <seed>    from each base's own ending, a random walk that never drops below its
//                                                kills: does a small change of timers or ending reach more?
//   lastlap balance <bases> <D> <pairs 0|1> [states]
//       the ratio of (L+1)-kill to L-kill endings by detailed balance. Move: one timer (or, with pairs, two) shifted
//       by 1..D either way; it is its own reverse, so  count(L+1)/count(L) = rate(L -> L+1) / rate(L+1 -> L).
//       The forward rate is measured on the start states (the bases' own endings, or the WIN lines of a jitter run
//       given as <states>, which must be unbiased samples), the backward rate on every (L+1) state they reach.
//   lastlap subset <bases> <J> <G> <N> <seed> [L0=6]
//       how rare many-kill endings are among (base, timers within -J..J, stream within -G..G, ending), by subset
//       simulation: N plain samples, then for each level L a random walk of N steps that stays inside "at least L
//       kills" and measures how often it is inside "at least L + 1". Prints the endings it meets with 15 or 16.
//   lastlap show <bases>                         each base's own ending: every Magikoopa's last pick (update@stream index)
// Environment: LASTLAP_T (default 9600), LASTLAP_WIN (print endings with at least this many kills, default 15),
// LASTLAP_FORCE_K0=<update> (see run2; a what-if, not a real state).
#define LOCKSIM_LIB
#include "locksim.c"

enum { KLAST = 158, MAXBASE = 4096 };
static int T_START = 9600, KFIRST, WIN = 15;
static uint8_t bits[NBITS];
static long hist[17], hist_strict[17];
static long by_g[65][17], by_draws[16][17];
static long n_end, MAXPRINT = 200000;       // LASTLAP_MAXPRINT: most WIN lines a jitter, nudge or pairs run prints
static int cur_base, cur_g, cur_j[16], best_kills;
static long n_win;

static int FORCE_FROM = 1 << 30, n915, pidx[16];   // pidx: stream index of each Magikoopa's latest target pick
static long cls[17][17][17];                     // [visible and hittable][last pick had k = 0][kills]
static long al[512][17], al16[512][17];          // [stream index at update 9915 - AL0][kills]; al16: 16 visible, 16 on track
static long k0_n[512], k0_hit[512], k1_n[512], k1_hit[512];
enum { AL0 = 7900 };

// lock_run with two additions: the stream index at update 9915 is noted, and with LASTLAP_FORCE_K0=<update> every
// target pick a Magikoopa makes on leaving the attack state from that update on is made with counter k = 0.
static void run2(Lock *s, int until) {
    for (; s->t < until; s->t++) {
        int t = s->t;
        if (t == 9915) n915 = s->n;
        if (t >= BOUNCE0 && (t - BOUNCE0) % BOUNCE_DT == 0) { int k = (t - BOUNCE0) / BOUNCE_DT; if (!(k < NBITS && bits[k])) s->n++; }
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s->n += 3;
        for (int i = 15; i >= 0; i--) if (s->m[i].next == t) {
            if (s->m[i].phase == PREPICK) { pidx[i] = s->n; if (t >= FORCE_FROM) s->m[i].k = 0; }
            step_actor(s, &s->m[i]);
        }
    }
}

static inline int timed(const Kameck *a) {       // visible at the event and able to be hit (kill_cell without the place)
    if (!(a->phase == SHOT || a->phase == POST || a->phase == PREPICK) || a->enter > EVENT - 5) return 0;
    return !(a->phase == PREPICK && a->next <= EVENT);
}

static void leaf(const Lock *s) {
    int k = 0, ks = 0, v = 0, z = 0, d = 0;
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &s->m[i];
        z += a->ku == 0;
        if (!timed(a)) continue;
        int h = kill_pos(a->x, a->y), q = n915 - AL0;
        v++; k += h; ks += strict_pos(a->x, a->y);
        if (q >= 0 && q < 512) { if (a->ku == 0) { k0_n[q]++; k0_hit[q] += h; } else if (a->ku == 1) { k1_n[q]++; k1_hit[q] += h; } }
    }
    cls[v][z][k]++;
    { int q = n915 - AL0; if (q >= 0 && q < 512) { al[q][k]++; if (v == 16 && z == 16) al16[q][k]++; } }
    for (int b = KFIRST; b <= KLAST; b++) d += !bits[b];
    hist[k]++; hist_strict[ks]++; by_g[cur_g + 32][k]++; by_draws[d][k]++; n_end++;
    if (k > best_kills) best_kills = k;
    if (k >= WIN && ++n_win <= MAXPRINT) {     // (a run once wrote 133 GB of these lines: hence the cap)
        printf("WIN kills=%d strict=%d base=%d stream%+d timers", k, ks, cur_base, cur_g);
        for (int i = 0; i < 16; i++) printf(" %d", cur_j[i]);
        printf(" ending ");
        for (int b = KFIRST; b <= KLAST; b++) putchar('0' + bits[b]);
        printf(" picks");
        for (int i = 0; i < 16; i++) {
            const Kameck *a = &s->m[i];
            printf(" m%d:%d/k%d/(%d,%d)%s", i, a->tp, a->ku, (int)(a->x / 16.0f), (int)(a->y / 16.0f + 0.5f),
                   !timed(a) ? "/hidden" : kill_pos(a->x, a->y) ? "" : "/miss");
        }
        printf(" stream index at the event %d\n", s->n);
    }
}

static void walk(const Lock *s, int k) {
    if (k > KLAST) { Lock c = *s; run2(&c, EVENT); leaf(&c); return; }
    for (int b = 1; b >= 0; b--) {
        bits[k] = (uint8_t)b;
        Lock c = *s; int until = BOUNCE0 + BOUNCE_DT * (k + 1);
        run2(&c, until < EVENT ? until : EVENT);
        walk(&c, k + 1);
    }
}

// every ending of one variant of a base state
static void variant(const Lock *base, const int *dj, int g) {
    Lock c = *base;
    for (int i = 0; i < 16; i++) { cur_j[i] = dj ? dj[i] : 0; c.m[i].next += cur_j[i]; if (c.m[i].next < T_START) c.m[i].next = T_START; }
    cur_g = g; c.n += g;
    run2(&c, BOUNCE0 + BOUNCE_DT * KFIRST);
    walk(&c, KFIRST);
}


static void report(const char *what) {
    printf("%s: %ld endings\n", what, n_end);
    printf("kills (extended rule):");
    for (int k = 0; k <= 16; k++) if (hist[k]) printf(" %d:%ld", k, hist[k]);
    printf("\nkills (strict rule):  ");
    for (int k = 0; k <= 16; k++) if (hist_strict[k]) printf(" %d:%ld", k, hist_strict[k]);
    printf("\nclasses: visible and hittable at the event / last picks with k = 0: endings, mean kills, then endings with 10 11 12 13 14 15 16 kills\n");
    for (int v = 16; v >= 12; v--) for (int z = 16; z >= 10; z--) {
        long t = 0; double m = 0; for (int k = 0; k <= 16; k++) { t += cls[v][z][k]; m += (double)k * cls[v][z][k]; }
        if (!t) continue;
        printf("  %2d/%2d: %11ld  %.3f ", v, z, t, m / t); for (int k = 10; k <= 16; k++) printf(" %ld", cls[v][z][k]); printf("\n");
    }
    printf("by stream index at update 9915: endings, mean kills, hit rate of visible k=0 picks and of k=1 picks, endings with 10+ and 12+ kills;\n"
           "  then for endings with 16 visible and 16 on track: endings, mean kills, endings with 12 13 14 15 16 kills\n");
    for (int q = 0; q < 512; q++) {
        long t = 0, t16 = 0, hi = 0, hi12 = 0; double m = 0, m16 = 0;
        for (int k = 0; k <= 16; k++) { t += al[q][k]; m += (double)k * al[q][k]; t16 += al16[q][k]; m16 += (double)k * al16[q][k]; if (k >= 10) hi += al[q][k]; if (k >= 12) hi12 += al[q][k]; }
        if (t < 1000) continue;
        printf("  %d: %10ld %.3f  k0 %.3f k1 %.3f  %ld %ld |", q + AL0, t, m / t, k0_n[q] ? (double)k0_hit[q] / k0_n[q] : 0, k1_n[q] ? (double)k1_hit[q] / k1_n[q] : 0, hi, hi12);
        if (t16) { printf(" %ld %.3f ", t16, m16 / t16); for (int k = 12; k <= 16; k++) printf(" %ld", al16[q][k]); }
        printf("\n");
    }
    printf("by bounce draws in the walked endings (rows) against kills 11..16:\n");
    for (int d = 0; d < 16; d++) { long t = 0; for (int k = 0; k <= 16; k++) t += by_draws[d][k]; if (!t) continue;
        printf("  %2d draws: %12ld endings;", d, t); for (int k = 11; k <= 16; k++) printf(" %d:%ld", k, by_draws[d][k]); printf("\n"); }
    int any = 0; for (int g = 0; g < 65; g++) if (g != 32) for (int k = 0; k <= 16; k++) any |= by_g[g][k] != 0;
    if (any) { printf("by stream shift (rows) against kills 11..16:\n");
        for (int g = 0; g < 65; g++) { long t = 0; for (int k = 0; k <= 16; k++) t += by_g[g][k]; if (!t) continue;
            printf("  %+3d: %12ld endings;", g - 32, t); for (int k = 11; k <= 16; k++) printf(" %d:%ld", k, by_g[g][k]); printf("\n"); } }
    printf("endings with at least %d kills: %ld\n", WIN, n_win);
}

static uint64_t rs;
static inline uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }
static inline int uni(int j) { return j ? (int)(rnd() % (uint64_t)(2 * j + 1)) - j : 0; }

// ---- subset simulation ----
typedef struct { int base, g, kills, n9, tpmin, tpmax; int8_t dj[16]; uint16_t suf; uint8_t v, z; } St;
static Lock BASE[MAXBASE]; static int NB, NS;

static int eval1(St *x, Lock *out) {
    Lock c = BASE[x->base];
    for (int i = 0; i < 16; i++) { c.m[i].next += x->dj[i]; if (c.m[i].next < T_START) c.m[i].next = T_START; }
    c.n += x->g;
    for (int b = KFIRST; b <= KLAST; b++) bits[b] = (uint8_t)(x->suf >> (b - KFIRST) & 1);
    run2(&c, EVENT);
    int k = 0, v = 0, z = 0, lo = 1 << 30, hi = 0;
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &c.m[i]; z += a->ku == 0;
        if (!timed(a)) continue;
        v++; if (kill_pos(a->x, a->y)) { k++; if (a->tp < lo) lo = a->tp; if (a->tp > hi) hi = a->tp; }
    }
    x->kills = k; x->v = (uint8_t)v; x->z = (uint8_t)z; x->n9 = n915; x->tpmin = lo; x->tpmax = hi;
    if (out) *out = c;
    return k;
}

static int mutate(St *y, int J, int G) {
    unsigned r = (unsigned)(rnd() % 100);
    if (r < 50) { int i = (int)(rnd() % 16), v = y->dj[i] + ((rnd() & 1) ? 1 : -1); if (v < -J || v > J) return 0; y->dj[i] = (int8_t)v; return 1; }
    if (r < 70) { int i = (int)(rnd() % 16), v = uni(J); if (v == y->dj[i]) return 0; y->dj[i] = (int8_t)v; return 1; }
    if (r < 85) { y->suf ^= (uint16_t)(1u << (rnd() % (uint64_t)NS)); return 1; }
    if (r < 95) { if (!G) return 0; int v = y->g + ((rnd() & 1) ? 1 : -1); if (v < -G || v > G) return 0; y->g = v; return 1; }
    { int b = (int)(rnd() % (uint64_t)NB); if (b == y->base) return 0; y->base = b; return 1; }
}

typedef struct { long n, v16, z16, vz; double v, z, tpmin, tpmax; long n9[64], draws[16], base[MAXBASE]; } Feat;
static void feat_add(Feat *f, const St *x) {
    f->n++; f->v += x->v; f->z += x->z; f->v16 += x->v == 16; f->z16 += x->z == 16; f->vz += x->v == 16 && x->z == 16;
    if (x->kills) { f->tpmin += x->tpmin; f->tpmax += x->tpmax; }
    int q = (x->n9 - 8060) / 4; if (q < 0) q = 0; if (q > 63) q = 63; f->n9[q]++;
    f->draws[NS - __builtin_popcount(x->suf)]++; f->base[x->base]++;
}
static void feat_print(const Feat *f, const char *name) {
    if (!f->n) return;
    printf("  %s: %ld samples; visible %.2f (all 16: %.4f), last picks with k = 0 %.2f (all 16: %.4f), both %.5f; first and last killing pick at %.0f and %.0f\n",
           name, f->n, f->v / f->n, (double)f->v16 / f->n, f->z / f->n, (double)f->z16 / f->n, (double)f->vz / f->n, f->tpmin / f->n, f->tpmax / f->n);
    printf("    share by stream index at update 9915 (4 wide, from):");
    for (int q = 0; q < 64; q++) if ((double)f->n9[q] / f->n >= 0.01) printf(" %d:%.3f", 8060 + 4 * q, (double)f->n9[q] / f->n);
    printf("\n    share by bounce draws in the ending:");
    for (int d = 0; d <= NS; d++) printf(" %d:%.3f", d, (double)f->draws[d] / f->n);
    int top = 0; for (int b = 0; b < NB; b++) if (f->base[b] > f->base[top]) top = b;
    int used = 0; for (int b = 0; b < NB; b++) used += f->base[b] > 0;
    printf("\n    bases present: %d of %d; the commonest (base %d) has %.3f\n", used, NB, top, (double)f->base[top] / f->n);
}

static uint64_t st_hash(const St *x) {
    uint64_t h = 1469598103934665603ull * (uint64_t)(x->base + 1) ^ (uint64_t)(x->g + 64) * 0x9E3779B97F4A7C15ull ^ (uint64_t)x->suf << 40;
    for (int i = 0; i < 16; i++) h = (h ^ (uint64_t)(x->dj[i] + 64)) * 1099511628211ull;
    return h ? h : 1;
}
enum { HT = 1 << 20 };
static uint64_t seen[HT];
static int seen_add(uint64_t h) { uint32_t i = (uint32_t)(h >> 20) & (HT - 1); while (seen[i]) { if (seen[i] == h) return 0; i = (i + 1) & (HT - 1); } seen[i] = h; return 1; }

static void print_state(St *x) {
    Lock c; eval1(x, &c);
    printf("WIN kills=%d base=%d stream%+d timers", x->kills, x->base, x->g);
    for (int i = 0; i < 16; i++) printf(" %d", x->dj[i]);
    printf(" ending "); for (int b = KFIRST; b <= KLAST; b++) putchar('0' + (x->suf >> (b - KFIRST) & 1));
    printf(" index9915=%d picks", x->n9);
    for (int i = 0; i < 16; i++) { const Kameck *a = &c.m[i];
        printf(" m%d:%d@%d/k%d/(%d,%d)%s", i, a->tp, pidx[i], a->ku, (int)(a->x / 16.0f), (int)(a->y / 16.0f + 0.5f), !timed(a) ? "/hidden" : kill_pos(a->x, a->y) ? "" : "/miss"); }
    printf("\n");
}

static int blocked(const St *x) { for (int i = 0; i < 16; i++) if (BASE[x->base].m[i].next + x->dj[i] < T_START) return 1; return 0; }

// all neighbours of x under the move; calls f(y, ctx) for each one that is not blocked; returns how many moves there are
typedef void (*nbf)(St *y, void *ctx);
static long neighbours(const St *x, int D, int pairs, nbf f, void *ctx) {
    long tot = 0;
    if (!pairs) {
        for (int i = 0; i < 16; i++) for (int d = -D; d <= D; d++) { if (!d) continue; tot++;
            St y = *x; y.dj[i] = (int8_t)(y.dj[i] + d); if (blocked(&y)) continue; eval1(&y, 0); f(&y, ctx); }
    } else {
        for (int i = 0; i < 16; i++) for (int j = i + 1; j < 16; j++)
            for (int d = -D; d <= D; d++) for (int e = -D; e <= D; e++) { if (!d || !e) continue; tot++;
                St y = *x; y.dj[i] = (int8_t)(y.dj[i] + d); y.dj[j] = (int8_t)(y.dj[j] + e); if (blocked(&y)) continue; eval1(&y, 0); f(&y, ctx); }
    }
    return tot;
}
// LASTLAP_BOX=J: the start states were drawn with every timer within -J..J, so only such states count on the way back
static int BOX = 1000;
typedef struct { int target; long hit; } BackCtx;
static void back_f(St *y, void *ctx) {
    BackCtx *b = ctx; if (y->kills != b->target) return;
    for (int i = 0; i < 16; i++) if (y->dj[i] > BOX || y->dj[i] < -BOX) return;
    b->hit++;
}
typedef struct { int L, D, pairs; long hist[17], up; double inv; long distinct; } FwdCtx;
static void fwd_f(St *y, void *ctx) {
    FwdCtx *c = ctx;
    for (int i = 0; i < 16; i++) if (y->dj[i] > BOX || y->dj[i] < -BOX) return;     // with a box, the count is of states inside it
    c->hist[y->kills]++;
    if (y->kills != c->L + 1) return;
    BackCtx b = { c->L, 0 }; long tot = neighbours(y, c->D, c->pairs, back_f, &b);
    c->up++; c->inv += (double)tot / (double)b.hit;        // b.hit >= 1: the state we came from
    if (seen_add(st_hash(y))) { c->distinct++; if (y->kills >= WIN) print_state(y); }
}
static void balance(St *start, int n, int D, int pairs) {
    long nL[17] = {0}, moves[17] = {0}, up[17] = {0}, distinct[17] = {0}, hist[17][17]; double inv[17] = {0}; memset(hist, 0, sizeof hist);
    for (int q = 0; q < n; q++) {
        St x = start[q];
        if (blocked(&x)) continue;      // (jitter clamps such timers, so several timer settings are one state: not a uniform sample)
        eval1(&x, 0); int L = x.kills;
        FwdCtx c; memset(&c, 0, sizeof c); c.L = L; c.D = D; c.pairs = pairs;
        long tot = neighbours(&x, D, pairs, fwd_f, &c);
        nL[L]++; moves[L] += tot; up[L] += c.up; inv[L] += c.inv; distinct[L] += c.distinct;
        for (int k = 0; k <= 16; k++) hist[L][k] += c.hist[k];
        printf("BAL start %d kills %d moves %ld to_more %ld inv %.6g\n", q, L, tot, c.up, c.inv); fflush(stdout);
    }
    for (int L = 0; L <= 15; L++) { if (!nL[L]) continue;
        printf("from %d kills: %ld start states, %ld moves; a move lands on kills:", L, nL[L], moves[L]);
        for (int k = 0; k <= 16; k++) if (hist[L][k]) printf(" %d:%ld", k, hist[L][k]);
        double fwd = (double)up[L] / moves[L];
        printf("\n  rate %d -> %d: %.5g (%ld moves, %ld distinct states)", L, L + 1, fwd, up[L], distinct[L]);
        if (up[L]) { double back = up[L] / inv[L]; printf("; rate %d -> %d on those: %.5g (harmonic mean); ratio of %d-kill to %d-kill endings: %.4g = 1 in %.1f", L + 1, L, back, L + 1, L, fwd / back, back / fwd); }
        printf("\n");
    }
}

static void subset(int J, int G, long N, int L0) {
    enum { CAP = 200000 };
    St *seeds = malloc(sizeof(St) * CAP), *next = malloc(sizeof(St) * CAP); long ns = 0, hits = 0;
    long h0[17] = {0}; static Feat f0, fl;
    for (long r = 0; r < N; r++) {
        St x; x.base = (int)(rnd() % (uint64_t)NB); x.g = uni(G); x.suf = (uint16_t)(rnd() % (1u << NS));
        for (int i = 0; i < 16; i++) x.dj[i] = (int8_t)uni(J);
        eval1(&x, 0); h0[x.kills]++; feat_add(&f0, &x);
        if (x.kills >= L0) { hits++; if (ns < CAP) seeds[ns++] = x; else { long q = (long)(rnd() % (uint64_t)hits); if (q < CAP) seeds[q] = x; } }
    }
    double P = (double)hits / N;
    printf("plain samples: %ld; kills:", N); for (int k = 0; k <= 16; k++) if (h0[k]) printf(" %d:%ld", k, h0[k]);
    printf("\nP(at least %d kills) = %.4g\n", L0, P); feat_print(&f0, "all endings");
    long distinct15 = 0, distinct16 = 0, printed = 0;
    for (int L = L0; L <= 15 && ns > 0; L++) {
        long nn = 0, up = 0, steps = 0, acc = 0, prop = 0, hl[17] = {0}; memset(&fl, 0, sizeof fl);
        long per = N / ns + 1;
        for (long c = 0; c < ns && steps < N; c++) {
            St x = seeds[c];
            for (long q = 0; q < per && steps < N; q++, steps++) {
                St y = x;
                if (mutate(&y, J, G)) { prop++; if (eval1(&y, 0) >= L) { x = y; acc++; } }
                hl[x.kills]++; feat_add(&fl, &x);
                if (x.kills >= L + 1) { up++; if (nn < CAP) next[nn++] = x; else { long w = (long)(rnd() % (uint64_t)up); if (w < CAP) next[w] = x; } }
                if (x.kills >= 15 && seen_add(st_hash(&x))) { if (x.kills == 15) distinct15++; else distinct16++; if (printed++ < 400) print_state(&x); }
            }
        }
        double p = (double)up / steps;
        printf("level %d: %ld chains from %ld seeds, %ld steps, moves accepted %.3f; kills:", L, ns < steps ? ns : steps, ns, steps, prop ? (double)acc / prop : 0);
        for (int k = 0; k <= 16; k++) if (hl[k]) printf(" %d:%ld", k, hl[k]);
        printf("\n  P(at least %d | at least %d) = %.4g, so P(at least %d kills) = %.4g\n", L + 1, L, p, L + 1, P * p);
        char nm[64]; snprintf(nm, sizeof nm, "endings with at least %d kills", L); feat_print(&fl, nm);
        fflush(stdout);
        P *= p; St *t = seeds; seeds = next; next = t; ns = nn;
    }
    printf("distinct states met with 15 kills: %ld, with 16: %ld\n", distinct15, distinct16);
}

int main(int argc, char **argv) {
    init_stream(); KILL_EXT = 1;
    if (getenv("LASTLAP_T")) T_START = atoi(getenv("LASTLAP_T"));
    if (getenv("LASTLAP_WIN")) WIN = atoi(getenv("LASTLAP_WIN"));
    if (getenv("LASTLAP_FORCE_K0")) FORCE_FROM = atoi(getenv("LASTLAP_FORCE_K0"));
    if (getenv("LASTLAP_BOX")) BOX = atoi(getenv("LASTLAP_BOX"));
    if (getenv("LASTLAP_MAXPRINT")) MAXPRINT = atol(getenv("LASTLAP_MAXPRINT"));
    KFIRST = (T_START - BOUNCE0 + BOUNCE_DT - 1) / BOUNCE_DT;
    if (argc < 3) { fprintf(stderr, "usage: lastlap check|jitter|nudge|pairs|subset|climb <bases> ... | ladder <from> <to>\n"); return 2; }
    if (!strcmp(argv[1], "ladder") && argc >= 4) {
        printf("index  k=0123456789\n");
        for (int n = atoi(argv[2]); n <= atoi(argv[3]); n++) {
            printf("%5d    ", n);
            for (int k = 0; k < 10; k++) {
                Lock q; Kameck m; memset(&m, 0, sizeof m); q.n = n + 1; m.k = (uint8_t)k; pick(&q, &m, R[n], 0);
                putchar(!land(&m) ? 'x' : strict_pos(m.x, m.y) ? '#' : kill_pos(m.x, m.y) ? '+' : '.');
            }
            putchar('\n');
        }
        return 0;
    }
    static char line[MAXBASE][NBITS + 8]; Lock *base = BASE; int nb = 0;
    FILE *f = fopen(argv[2], "r"); if (!f) { perror(argv[2]); return 1; }
    while (nb < MAXBASE && fscanf(f, "%167s", line[nb]) == 1) {
        if (strlen(line[nb]) != NBITS) { fprintf(stderr, "base %d is not %d characters\n", nb, NBITS); return 1; }
        uint8_t b[NBITS]; for (int i = 0; i < NBITS; i++) b[i] = line[nb][i] == '1';
        lock_init(&base[nb]); lock_run(&base[nb], b, T_START); nb++;
    }
    fclose(f);
    memset(bits, 1, sizeof bits);
    printf("%d bases, state taken at update %d, bounces %d..%d walked (%d endings per state)\n", nb, T_START, KFIRST, KLAST, 1 << (KLAST - KFIRST + 1));
    if (!strcmp(argv[1], "check")) {
        for (int i = 0; i < nb; i++) {
            uint8_t b[NBITS]; for (int q = 0; q < NBITS; q++) b[q] = line[i][q] == '1';
            Lock s; lock_init(&s); lock_run(&s, b, EVENT);
            int own = 0; for (int q = 0; q < 16; q++) own += kill_cell(&s.m[q]);
            cur_base = i; best_kills = -1; variant(&base[i], 0, 0);
            printf("base %d: its own ending kills %d, the best of its endings kills %d\n", i, own, best_kills);
        }
        report("all bases, unchanged");
    } else if (!strcmp(argv[1], "jitter") && argc >= 6) {
        int J = atoi(argv[3]); long reps = atol(argv[4]); rs = strtoull(argv[5], 0, 0) * 0x9E3779B97F4A7C15ull + 1;
        int G = argc > 6 ? atoi(argv[6]) : 0; if (G > 32) G = 32;
        for (long r = 0; r < reps; r++) for (int i = 0; i < nb; i++) {
            int dj[16]; for (int q = 0; q < 16; q++) dj[q] = uni(J);
            cur_base = i; variant(&base[i], dj, uni(G));
        }
        printf("timers moved by up to %d, stream by up to %d, %ld variants of each base\n", J, G, reps);
        report("jitter");
    } else if (!strcmp(argv[1], "subset") && argc >= 7) {
        int J = atoi(argv[3]), G = atoi(argv[4]); long N = atol(argv[5]); rs = strtoull(argv[6], 0, 0) * 0x9E3779B97F4A7C15ull + 1;
        if (G > 32) G = 32;
        NB = nb; NS = KLAST - KFIRST + 1;
        printf("timers within %d, stream within %d, %ld samples per level, seed %s\n", J, G, N, argv[6]);
        subset(J, G, N, argc > 7 ? atoi(argv[7]) : 6);
    } else if (!strcmp(argv[1], "balance") && argc >= 5) {
        int D = atoi(argv[3]), pairs = atoi(argv[4]); NB = nb; NS = KLAST - KFIRST + 1;
        static St start[20000]; int n = 0;
        if (argc > 5) {
            FILE *g = fopen(argv[5], "r"); if (!g) { perror(argv[5]); return 1; } char buf[4096];
            while (n < 20000 && fgets(buf, sizeof buf, g)) {
                char *q = strstr(buf, "base="); if (strncmp(buf, "WIN", 3) || !q) continue;
                St x; memset(&x, 0, sizeof x); int off = 0, gg = 0;
                if (sscanf(q, "base=%d stream%d timers%n", &x.base, &gg, &off) < 2) continue;
                x.g = gg; q += off;
                for (int i = 0; i < 16; i++) { int v, o; sscanf(q, " %d%n", &v, &o); x.dj[i] = (int8_t)v; q += o; }
                char e[32]; sscanf(q, " ending %31s", e);
                for (int b = 0; b < NS && e[b]; b++) if (e[b] == '1') x.suf |= (uint16_t)(1u << b);
                start[n++] = x;
            }
            fclose(g);
        } else for (int i = 0; i < nb; i++) {
            St x; memset(&x, 0, sizeof x); x.base = i;
            for (int b = KFIRST; b <= KLAST; b++) if (line[i][b] == '1') x.suf |= (uint16_t)(1u << (b - KFIRST));
            start[n++] = x;
        }
        printf("%d start states, one timer%s shifted by 1..%d either way\n", n, pairs ? " or rather two timers" : "", D);
        balance(start, n, D, pairs);
    } else if (!strcmp(argv[1], "show")) {
        NB = nb; NS = KLAST - KFIRST + 1;
        for (int i = 0; i < nb; i++) {
            St x; memset(&x, 0, sizeof x); x.base = i;
            for (int b = KFIRST; b <= KLAST; b++) if (line[i][b] == '1') x.suf |= (uint16_t)(1u << (b - KFIRST));
            print_state(&x);
        }
    } else if (!strcmp(argv[1], "climb") && argc >= 6) {
        int J = atoi(argv[3]); long steps = atol(argv[4]); rs = strtoull(argv[5], 0, 0) * 0x9E3779B97F4A7C15ull + 1;
        NB = nb; NS = KLAST - KFIRST + 1; int better = 0;
        for (int i = 0; i < nb; i++) {
            St x; memset(&x, 0, sizeof x); x.base = i;
            for (int b = KFIRST; b <= KLAST; b++) if (line[i][b] == '1') x.suf |= (uint16_t)(1u << (b - KFIRST));
            int own = eval1(&x, 0), L = own, best = own, dist = 0; long acc = 0, at = 0;
            for (long q = 0; q < steps; q++) {
                St y = x; unsigned r = (unsigned)(rnd() % 100);      // the base itself never changes here
                if (r < 60) { int m = (int)(rnd() % 16), v = y.dj[m] + ((rnd() & 1) ? 1 : -1); if (v < -J || v > J) continue; y.dj[m] = (int8_t)v; }
                else if (r < 85) { int m = (int)(rnd() % 16); y.dj[m] = (int8_t)uni(J); }
                else y.suf ^= (uint16_t)(1u << (rnd() % (uint64_t)NS));
                if (eval1(&y, 0) < L) continue;
                x = y; acc++;
                if (x.kills > best) { best = x.kills; at = q; dist = 0; for (int m = 0; m < 16; m++) dist += abs(x.dj[m]); if (best >= WIN) print_state(&x); L = best; }
            }
            better += best > own;
            printf("base %d: own ending %d kills; best reached %d (after %ld steps, timers moved by %d updates in total); %ld moves kept\n", i, own, best, at, dist, acc);
            fflush(stdout);
        }
        printf("%d of %d bases reached more kills than their own ending\n", better, nb);
    } else if (!strcmp(argv[1], "nudge") && argc >= 4) {
        int D = atoi(argv[3]);
        for (int i = 0; i < nb; i++) {
            long w0 = n_win; best_kills = -1; cur_base = i;
            for (int q = 0; q < 16; q++) for (int d = -D; d <= D; d++) { if (!d) continue; int dj[16] = {0}; dj[q] = d; variant(&base[i], dj, 0); }
            printf("base %d: one timer moved by up to %d: best %d kills, %ld endings with at least %d\n", i, D, best_kills, n_win - w0, WIN);
        }
        report("one timer moved");
    } else if (!strcmp(argv[1], "pairs") && argc >= 4) {
        int D = atoi(argv[3]);
        for (int i = 0; i < nb; i++) {
            long w0 = n_win; best_kills = -1; cur_base = i;
            for (int q = 0; q < 16; q++) for (int p = q + 1; p < 16; p++)
                for (int d = -D; d <= D; d++) for (int e = -D; e <= D; e++) { if (!d || !e) continue; int dj[16] = {0}; dj[q] = d; dj[p] = e; variant(&base[i], dj, 0); }
            printf("base %d: two timers moved by up to %d: best %d kills, %ld endings with at least %d\n", i, D, best_kills, n_win - w0, WIN);
            fflush(stdout);
        }
        report("two timers moved");
    } else { fprintf(stderr, "unknown mode or missing arguments\n"); return 2; }
    return 0;
}
