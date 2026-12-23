// Lean model of the N7Q-04Y-GSF lock in C (same model as locksim.py, which documents it and is the reference).
// Build: cc -O2 -ffp-contract=off -o extracted/locksim locksim.c
//   locksim state <bits> [until=10105]   print each Magikoopa: x y phase next (compare with locksim.py)
//   locksim mc <count> <seed>            random patterns: histogram of how many Magikoopas stand, in the attack
//                                        state, in a bob-omb cell at the event (see kill_cell)
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { T0 = 468, BOUNCE0 = 563, BOUNCE_DT = 60, PERIODIC0 = 615, PERIODIC_DT = 190, EVENT = 10105, NBITS = 160 };
enum { SHOT, POST, PREPICK, HIDE, TELE, ATTACK };
static const char *PHASE[] = {"shot", "post-shot", "pre-pick", "hide", "teleport", "attack-wait"};
#define NSTREAM 16384
static uint32_t R[NSTREAM];            // the fixed stream
static const float FLOORS[11] = {16.0f, 31.95f, 47.95f, 64.0f, 80.0f, 96.0f, 112.0f, 128.0f, 143.95f, 159.95f, 176.0f};

typedef struct { float x, y, cx, cy; int32_t next, enter, tp; uint8_t phase, k, ku; } Kameck;
// enter: update it last became visible; tp, ku: update and counter value of its last target pick made on leaving
// the attack state (the pick its next teleport uses)
typedef struct { int32_t t, n; Kameck m[16]; } Lock;

static inline float f01(uint32_t v) { union { uint32_t u; float f; } c = { v >> 9 | 0x3f800000u }; return c.f - 1.0f; }

static void init_stream(void) {
    uint32_t x = 1, y = 0x6C078967, z = 0x714ACB41, w = 0x48077044;
    for (int i = 0; i < NSTREAM; i++) {
        uint32_t t = x ^ (x << 11); x = y; y = z; z = w; w = t ^ (t >> 8) ^ w ^ (w >> 19); R[i] = w;
    }
}

static inline void pick(Lock *s, Kameck *a, uint32_t v1, int clamp_hi) {
    float dk = (float)a->k * ((v1 & 1) ? -16.0f : 16.0f);
    float pm = (R[s->n++] & 1) ? 8.0f : -8.0f;
    float jit = f01(R[s->n++]) * 8.0f + -4.0f;
    float h = f01(R[s->n++]) * 160.0f + -80.0f;
    if (h < -80.0f) h = -80.0f;
    if (clamp_hi && h > 80.0f) h = 80.0f;
    a->k = a->k + 1 < 10 ? a->k + 1 : 0;
    a->cx = 944.0f + dk + pm + jit; a->cy = 108.0f + h;
}

static inline int land(Kameck *a) {
    if (a->cx < 816.0f) return 0;
    int r = 10; while (r >= 0 && FLOORS[r] > a->cy) r--;
    if (r < 0) return 0;
    a->x = a->cx; a->y = FLOORS[r]; return 1;
}

static void lock_init(Lock *s) {
    static const float xs[16] = {840, 856, 872, 888, 904, 920, 936, 952, 968, 984, 1016, 1032, 1048, 1064, 1080, 1112};
    s->n = 0;
    for (int i = 0; i < 16; i++) {
        Kameck *a = &s->m[i];
        a->x = a->cx = xs[i]; a->y = a->cy = 16.0f;
        s->n += 3;
        a->k = (uint8_t)(int)(f01(R[s->n++]) * 9.0f);
        a->tp = -100000; a->ku = 255;
        a->phase = SHOT; a->enter = T0; a->next = T0 + (int)(30.0f * f01(R[s->n++]) + 50.0f) + 98;
    }
    s->n += 105;
    s->t = T0 + 1;
}

static inline void step_actor(Lock *s, Kameck *a) {
    int t = s->t, low = a->y < 40.0f;
    switch (a->phase) {
    case SHOT: s->n++; a->phase = POST; a->next = t + (low ? 46 : 30); break;
    case POST: a->phase = PREPICK; a->next = t + (int)(30.0f * f01(R[s->n++]) + 30.0f) + 1; break;
    case PREPICK: a->tp = t; a->ku = a->k; { uint32_t v = R[s->n++]; pick(s, a, v, 0); } a->phase = HIDE; a->next = t + 10; break;
    case HIDE: a->phase = TELE; a->next = t + 60 + (int)(R[s->n++] >> 28) - 1; break;
    case TELE: {
        int tries = 0;
        while (!land(a)) {
            uint32_t v = R[s->n++];
            if (++tries > 7) { a->k = (uint8_t)(((uint64_t)v * a->k) >> 32); a->next = t + 60 + (int)(R[s->n++] >> 28) - 1; return; }
            // (pick() reads its remaining three values from the stream)
            pick(s, a, v, 1);
        }
        { uint32_t v = R[s->n++]; pick(s, a, v, 0); }
        a->phase = ATTACK; a->next = t + 10; break;
    }
    case ATTACK: a->phase = SHOT; a->enter = t; a->next = t + (int)(30.0f * f01(R[s->n++]) + 50.0f) + (low ? 11 : 0); break;
    }
}

// advance to update `until` (exclusive); bits[k] != 0 means duck on bounce k
static void lock_run(Lock *s, const uint8_t *bits, int until) {
    for (; s->t < until; s->t++) {
        int t = s->t;
        if (t >= BOUNCE0 && (t - BOUNCE0) % BOUNCE_DT == 0) { int k = (t - BOUNCE0) / BOUNCE_DT; if (!(k < NBITS && bits[k])) s->n++; }
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s->n += 3;
        for (int i = 15; i >= 0; i--) if (s->m[i].next == t) step_actor(s, &s->m[i]);
    }
}

// cells where a bob-omb is parked from early on until the event (column, row); see AGENTS.md
static uint8_t DOT[200][2] = {{53,2},{58,4},{67,5},{55,7},{62,7},{59,8},{65,8},{51,9},{53,10},{59,10},{64,10}};
static int NDOT = 11;
// For calibrating search cost only: pretend more cells kill, by adding random grid cells until there are n.
static void add_cells(int n, uint64_t seed) {
    uint64_t x = seed * 0x9E3779B97F4A7C15ull + 12345;
    while (NDOT < n && NDOT < 198) {
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        int c = 51 + (int)((x >> 8) % 18), r = 1 + (int)((x >> 40) % 11), dup = 0;
        for (int i = 0; i < NDOT; i++) dup |= DOT[i][0] == c && DOT[i][1] == r;
        if (!dup) { DOT[NDOT][0] = (uint8_t)c; DOT[NDOT][1] = (uint8_t)r; NDOT++; }
    }
}
// Where a visible Magikoopa dies at the event. Strict (KILL_EXT = 0): the cell of a parked bob-omb. Extended
// (KILL_EXT = 1, from 17 deaths in 110 logged Magikoopas, AGENTS.md "Kill zone"): also the same row within 13 px of a
// bob-omb's centre (deaths seen at 12.2, 12.9 and 13.3 px, a survivor at 14.9), and the dotted cells (59,4) and
// (55,8) that touch a bob-omb cell (3 of 3 died there). strict_pos() is always the strict test.
static int KILL_EXT = 0;
static int strict_pos(float x, float y) {
    int c = (int)(x / 16.0f), r = (int)(y / 16.0f + 0.5f);
    for (int i = 0; i < NDOT; i++) if (DOT[i][0] == c && DOT[i][1] == r) return 1;
    return 0;
}
static int kill_pos(float x, float y) {
    if (strict_pos(x, y)) return 1;
    if (!KILL_EXT) return 0;
    int c = (int)(x / 16.0f), r = (int)(y / 16.0f + 0.5f);
    if ((c == 59 && r == 4) || (c == 55 && r == 8)) return 1;
    for (int i = 0; i < NDOT; i++) if (DOT[i][1] == r) { float dx = x - (16.0f * DOT[i][0] + 8.0f); if (dx <= 13.0f && dx >= -13.0f) return 1; }
    return 0;
}
static int kill_cell(const Kameck *a) {
    // in the attack state = can be hit. One that became visible on update 10104 survived in a bob-omb cell (the
    // P-blocks were already solid), so require it to be visible a few updates before the event.
    if (!(a->phase == SHOT || a->phase == POST || a->phase == PREPICK) || a->enter > EVENT - 5) return 0;
    // One whose next pick (the start of its vanish) is due on the event update itself survived in a bob-omb cell
    // beside four that died (run hand1, 2026-11-12); one due 2 updates later died. Due 1 later: not seen.
    if (a->phase == PREPICK && a->next <= EVENT) return 0;
    return kill_pos(a->x, a->y);
}

#ifndef LOCKSIM_LIB
static uint64_t rs;
static inline uint64_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs; }

int main(int argc, char **argv) {
    init_stream();
    if (argc >= 3 && !strcmp(argv[1], "state")) {
        uint8_t bits[NBITS] = {0}; int until = argc > 3 ? atoi(argv[3]) : EVENT;
        for (int i = 0; argv[2][i] && i < NBITS; i++) bits[i] = argv[2][i] == '1';
        Lock s; lock_init(&s); lock_run(&s, bits, until);
        for (int i = 0; i < 16; i++) printf("%2d x=%8.2f y=%6.2f %-11s next=%d%s\n", i, s.m[i].x, s.m[i].y, PHASE[s.m[i].phase], s.m[i].next, kill_cell(&s.m[i]) ? "  KILL-CELL" : "");
        printf("draws used: %d\n", s.n);
        return 0;
    }
    if (argc >= 4 && !strcmp(argv[1], "mc")) {
        long cnt = atol(argv[2]); rs = strtoull(argv[3], 0, 0) * 0x9E3779B97F4A7C15ull + 1;
        if (argc > 5) add_cells(atoi(argv[4]), strtoull(argv[5], 0, 0));   // calibration: mc <count> <seed> <cells> <cell seed>
        long hist[17] = {0}; int best = -1; uint8_t bb[NBITS]; double tot = 0;
        for (long j = 0; j < cnt; j++) {
            uint8_t bits[NBITS];
            for (int i = 0; i < NBITS; i += 64) { uint64_t v = rnd(); for (int q = 0; q < 64 && i + q < NBITS; q++) bits[i + q] = v >> q & 1; }
            Lock s; lock_init(&s); lock_run(&s, bits, EVENT);
            int k = 0; for (int i = 0; i < 16; i++) k += kill_cell(&s.m[i]);
            hist[k]++; tot += k;
            if (k > best) { best = k; memcpy(bb, bits, NBITS); }
        }
        for (int k = 0; k <= 16; k++) if (hist[k]) printf("%2d in kill cells: %ld\n", k, hist[k]);
        printf("mean per Magikoopa: %.4f (cells: %d)\n", tot / cnt / 16, NDOT);
        printf("best %d: ", best); for (int i = 0; i < NBITS; i++) putchar('0' + bb[i]); putchar('\n');
        return 0;
    }
    fprintf(stderr, "usage: locksim state <bits> [until] | mc <count> <seed>\n");
    return 2;
}
#endif
