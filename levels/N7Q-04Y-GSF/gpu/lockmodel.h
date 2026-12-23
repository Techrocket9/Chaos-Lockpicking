// Device/host port of the lean lock model (locksim.c) and of the steering functions of locksteer.c.
// Every function here is a line-for-line port; float expressions keep the C sources' operand order, and the device
// build must use nvcc --fmad=false (the C code is built with -ffp-contract=off) so nothing is fused.
//
// Two layers:
//   Lock / Kameck   the full model with float positions, identical in layout to locksim.c. Used to prove the port
//                   bit for bit against locksim.c, and for host-side re-simulation of solutions.
//   AV ("actor view") what the future of a Magikoopa depends on (locksteer.c's state_key comment): phase, counter,
//                   next event, under water or not, in kill position or not, and for a pending teleport whether the
//                   target is rejected / under water / a kill position. score1x() and the key work on views, so the
//                   same code serves the full model and the compact search state (lockcompact.h).
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>

#if defined(__CUDACC__)
#define HD __host__ __device__
#else
#define HD
#endif

enum { T0 = 468, BOUNCE0 = 563, BOUNCE_DT = 60, PERIODIC0 = 615, PERIODIC_DT = 190, EVENT = 10105, NBITS = 160 };
enum { SHOT, POST, PREPICK, HIDE, TELE, ATTACK };
enum { NSTREAM = 16384 };

struct Kameck { float x, y, cx, cy; int32_t next, enter, tp; uint8_t phase, k, ku; };
struct Lock { int32_t t, n; Kameck m[16]; };

// Search parameters (locksteer.c's globals). One copy lives in device constant memory.
struct Params {
    float AUTH, SMIN, TP_MID, TP_HALF, NW, RHO, NOFF, TGT, W16, JIT;
    float WK[10];
    int32_t KILL_EXT, NDOT, NEED, MAXFAIL;   // MAXFAIL: stage 2 drops a state with more missed picks than this
    int32_t MAXBAD;                          // ... or with more Magikoopas below SMIN than this (walk(): the same number)
    uint64_t seed;
    uint8_t DOT[200][2];
};

static inline void params_default(Params *P) {
    memset(P, 0, sizeof *P);
    P->AUTH = 12.0f; P->SMIN = -4.5f; P->TP_MID = 9950.0f; P->TP_HALF = 45.0f; P->NW = 16.0f; P->RHO = 0.0117f;
    P->NOFF = 0.0f; P->TGT = 8160.0f; P->W16 = 0.0f; P->JIT = 2e-3f;
    static const float wk[10] = {-1.66f, -2.66f, -9.0f, -2.53f, -3.0f, -2.81f, -2.21f, -3.0f, -2.66f, -2.12f};
    for (int i = 0; i < 10; i++) P->WK[i] = wk[i];
    static const uint8_t dot[11][2] = {{53,2},{58,4},{67,5},{55,7},{62,7},{59,8},{65,8},{51,9},{53,10},{59,10},{64,10}};
    for (int i = 0; i < 11; i++) { P->DOT[i][0] = dot[i][0]; P->DOT[i][1] = dot[i][1]; }
    P->NDOT = 11; P->KILL_EXT = 0; P->NEED = 15; P->MAXFAIL = 1; P->MAXBAD = 1; P->seed = 1;
}

static inline void init_stream(uint32_t *R) {
    uint32_t x = 1, y = 0x6C078967, z = 0x714ACB41, w = 0x48077044;
    for (int i = 0; i < NSTREAM; i++) {
        uint32_t t = x ^ (x << 11); x = y; y = z; z = w; w = t ^ (t >> 8) ^ w ^ (w >> 19); R[i] = w;
    }
}

HD inline float f01(uint32_t v) { union { uint32_t u; float f; } c; c.u = v >> 9 | 0x3f800000u; return c.f - 1.0f; }
HD inline float floor_y(int r) {
    const float FLOORS[11] = {16.0f, 31.95f, 47.95f, 64.0f, 80.0f, 96.0f, 112.0f, 128.0f, 143.95f, 159.95f, 176.0f};
    return FLOORS[r];
}
HD inline int popc16(unsigned v) { int n = 0; while (v) { v &= v - 1; n++; } return n; }

// ---- the target pick, on bare values (shared by the full and the compact model) ----
// Reads three more stream values at *n. Returns the target in *cx, *cy and advances the counter *k.
HD inline void pick_raw(int *n, int *k, uint32_t v1, int clamp_hi, const uint32_t *R, float *cx, float *cy) {
    float dk = (float)*k * ((v1 & 1) ? -16.0f : 16.0f);
    float pm = (R[(*n)++] & 1) ? 8.0f : -8.0f;
    float jit = f01(R[(*n)++]) * 8.0f + -4.0f;
    float h = f01(R[(*n)++]) * 160.0f + -80.0f;
    if (h < -80.0f) h = -80.0f;
    if (clamp_hi && h > 80.0f) h = 80.0f;
    *k = *k + 1 < 10 ? *k + 1 : 0;
    *cx = 944.0f + dk + pm + jit; *cy = 108.0f + h;
}
// Where a target lands: 0 if rejected, else the position in *x, *y.
HD inline int land_raw(float cx, float cy, float *x, float *y) {
    if (cx < 816.0f) return 0;
    int r = 10; while (r >= 0 && floor_y(r) > cy) r--;
    if (r < 0) return 0;
    *x = cx; *y = floor_y(r); return 1;
}

// ---- kill position (locksim.c strict_pos / kill_pos) ----
HD inline int strict_pos(float x, float y, const Params *P) {
    int c = (int)(x / 16.0f), r = (int)(y / 16.0f + 0.5f);
    for (int i = 0; i < P->NDOT; i++) if (P->DOT[i][0] == c && P->DOT[i][1] == r) return 1;
    return 0;
}
HD inline int ext_pos(float x, float y, const Params *P) {      // kill_pos() with KILL_EXT = 1
    if (strict_pos(x, y, P)) return 1;
    int c = (int)(x / 16.0f), r = (int)(y / 16.0f + 0.5f);
    if ((c == 59 && r == 4) || (c == 55 && r == 8)) return 1;
    for (int i = 0; i < P->NDOT; i++) if (P->DOT[i][1] == r) { float dx = x - (16.0f * P->DOT[i][0] + 8.0f); if (dx <= 13.0f && dx >= -13.0f) return 1; }
    return 0;
}
HD inline int kill_pos(float x, float y, const Params *P) { return P->KILL_EXT ? ext_pos(x, y, P) : strict_pos(x, y, P); }

// ---- full model (locksim.c) ----
HD inline void pick(Lock *s, Kameck *a, uint32_t v1, int clamp_hi, const uint32_t *R) {
    int n = s->n, k = a->k; float cx, cy;
    pick_raw(&n, &k, v1, clamp_hi, R, &cx, &cy);
    s->n = n; a->k = (uint8_t)k; a->cx = cx; a->cy = cy;
}
HD inline int land(Kameck *a) { return land_raw(a->cx, a->cy, &a->x, &a->y); }

static inline void lock_init(Lock *s, const uint32_t *R) {
    static const float xs[16] = {840, 856, 872, 888, 904, 920, 936, 952, 968, 984, 1016, 1032, 1048, 1064, 1080, 1112};
    memset(s, 0, sizeof *s);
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

HD inline void step_actor(Lock *s, Kameck *a, const uint32_t *R) {
    int t = s->t, low = a->y < 40.0f;
    switch (a->phase) {
    case SHOT: s->n++; a->phase = POST; a->next = t + (low ? 46 : 30); break;
    case POST: a->phase = PREPICK; a->next = t + (int)(30.0f * f01(R[s->n++]) + 30.0f) + 1; break;
    case PREPICK: a->tp = t; a->ku = a->k; { uint32_t v = R[s->n++]; pick(s, a, v, 0, R); } a->phase = HIDE; a->next = t + 10; break;
    case HIDE: a->phase = TELE; a->next = t + 60 + (int)(R[s->n++] >> 28) - 1; break;
    case TELE: {
        int tries = 0;
        while (!land(a)) {
            uint32_t v = R[s->n++];
            if (++tries > 7) { a->k = (uint8_t)(((uint64_t)v * a->k) >> 32); a->next = t + 60 + (int)(R[s->n++] >> 28) - 1; return; }
            pick(s, a, v, 1, R);
        }
        { uint32_t v = R[s->n++]; pick(s, a, v, 0, R); }
        a->phase = ATTACK; a->next = t + 10; break;
    }
    case ATTACK: a->phase = SHOT; a->enter = t; a->next = t + (int)(30.0f * f01(R[s->n++]) + 50.0f) + (low ? 11 : 0); break;
    }
}

HD inline int kill_cell_rule(const Kameck *a, int ext, const Params *P) {
    if (!(a->phase == SHOT || a->phase == POST || a->phase == PREPICK) || a->enter > EVENT - 5) return 0;
    // locksim.c, 2026-11-12: one whose pick (the start of its vanish) is due on the event update itself survived in
    // a bob-omb cell in the game (run hand1); due 2 updates later died; due 1 later has not been seen.
    if (a->phase == PREPICK && a->next <= EVENT) return 0;
    return ext ? ext_pos(a->x, a->y, P) : strict_pos(a->x, a->y, P);
}

// locksteer.c next_event / do_frame
HD inline int next_event(const Lock *s) {
    int t = 1 << 30;
    for (int i = 0; i < 16; i++) if (s->m[i].next < t) t = s->m[i].next;
    int p = s->t <= PERIODIC0 ? PERIODIC0 : PERIODIC0 + (s->t - PERIODIC0 + PERIODIC_DT - 1) / PERIODIC_DT * PERIODIC_DT;
    return p < t ? p : t;
}
HD inline void do_frame(Lock *s, int t, const uint32_t *R) {
    s->t = t;
    if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s->n += 3;
    for (int i = 15; i >= 0; i--) if (s->m[i].next == t) step_actor(s, &s->m[i], R);
    s->t = t + 1;
}
// Event-driven run with bounce draws on the updates sk[0..nsk) (ascending). A draw on update f comes before
// everything else on that update. Same result as stepping update by update (locksteer.c kills_for).
HD inline void run_schedule(Lock *s, const uint16_t *sk, int nsk, int until, const uint32_t *R) {
    int j = 0;
    for (;;) {
        int t = next_event(s);
        int lim = t < until ? t : until - 1;
        while (j < nsk && (int)sk[j] <= lim) { s->n++; j++; }
        if (t >= until) { s->t = until; return; }
        do_frame(s, t, R);
    }
}
// The slow, obvious way: one update at a time (locksteer.c kills_for's loop).
static inline void run_schedule_slow(Lock *s, const uint16_t *sk, int nsk, int until, const uint32_t *R) {
    int j = 0;
    for (; s->t < until; s->t++) {
        int t = s->t;
        if (j < nsk && sk[j] == t) { s->n++; j++; }
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s->n += 3;
        for (int i = 15; i >= 0; i--) if (s->m[i].next == t) step_actor(s, &s->m[i], R);
    }
}

// ---- actor view ----
struct AV { int32_t next; uint8_t phase, k, low, bob, eok, rej, tlow, tbob; };
// eok: became visible early enough (enter <= EVENT - 5). bob / tbob: kill position under the active rule.
HD inline AV view_of(const Kameck *a, const Params *P) {
    AV v; v.next = a->next; v.phase = a->phase; v.k = a->k; v.low = a->y < 40.0f; v.bob = (uint8_t)kill_pos(a->x, a->y, P);
    v.eok = a->enter <= EVENT - 5; v.rej = 0; v.tlow = 0; v.tbob = 0;
    if (a->phase == HIDE || a->phase == TELE) {
        if (a->cx < 816.0f) v.rej = 1;
        else { Kameck q = *a; land(&q); v.tlow = q.y < 40.0f; v.tbob = (uint8_t)kill_pos(q.x, q.y, P); }
    }
    return v;
}

// ---- locksteer.c score1x / score ----
HD inline float lgf(float p) { return p <= 0.0f ? -1e9f : p >= 1.0f ? 0.0f : logf(p); }
HD inline float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

HD inline float score1x(const AV *a, int *rem, const Params *P) {
    const float CYCLE = 230.0f;
    float best = -1e9f, cur = -1e9f; int base, bestrem = 0;
    float le = a->low ? 27.0f : 0.0f;       // under water: slower attack
    float tp0; int k0, j0 = 0;
    switch (a->phase) {
    case PREPICK: base = 0; if (a->bob && a->eok) cur = a->next > EVENT ? 0.0f : -1e9f; tp0 = (float)a->next; k0 = a->k; break;
    case POST: base = 1;    if (a->bob && a->eok) cur = lgf(clamp01((a->next + 60 - EVENT) / 30.0f)); tp0 = a->next + 45.5f; k0 = a->k; break;
    case SHOT: base = 2;    if (a->bob && a->eok) cur = lgf(clamp01((a->next + (le > 0 ? 46 : 30) + 60 - EVENT) / 30.0f));
                  tp0 = a->next + (le > 0 ? 46 : 30) + 45.5f; k0 = a->k; break;
    case ATTACK: base = 3;  if (a->bob && a->next <= EVENT - 5) cur = lgf(clamp01((169.0f + le - (EVENT - a->next)) / 58.0f));
                  tp0 = a->next + 140.0f + le; k0 = a->k; break;
    default: {    // HIDE or TELE: the pick is made, the teleport is still to come
        float enter = a->phase == TELE ? a->next + 10.0f : a->next + 76.5f;
        int rej = a->rej;
        if (!rej) {
            if (a->tbob && enter <= EVENT - 5) cur = lgf(clamp01((169.0f + (a->tlow ? 27.0f : 0.0f) - (EVENT - enter)) / 58.0f));
        } else if (enter <= EVENT - 5) cur = P->WK[a->k] + lgf(clamp01((169.0f - (EVENT - enter)) / 58.0f));
        tp0 = enter + 143.5f; k0 = a->k + 1 + rej; j0 = 1; base = (a->phase == TELE ? 7 : 8) + 4 * rej; break;
    } }
    if (cur > best) best = cur;
    for (int j = 0; j < 60; j++) {
        float tp = tp0 + j * CYCLE;
        if (tp > 10021.0f) break;
        int k = (k0 + 2 * j) % 10;
        float d = fabsf(tp - P->TP_MID) - P->TP_HALF, s = P->WK[k];
        if (k == 0 && j + j0 >= 1) s -= 0.29f;
        if (d > 0) { float r = d / (P->AUTH * (j + j0 + 1)); s -= 2.0f * r * r; }
        if (s > best) { best = s; bestrem = base + 12 * j; }
    }
    if (rem) *rem = bestrem;
    return best;
}
HD inline float dens_tab(float n, const Params *P) {
    float TGT = P->TGT;
    float X[6] = {7000, 8000, TGT, TGT + 12, TGT + 120, 12000}, Y[6] = {0.08f, 0.12f, 0.185f, 0.185f, 0.12f, 0.12f};
    for (int i = 0; i < 5; i++) if (n <= X[i + 1]) return Y[i] + (Y[i + 1] - Y[i]) * (n - X[i]) / (X[i + 1] - X[i]);
    return 0.12f;
}
HD inline float stream_term(int sn, int st, int remsum, const Params *P) {
    float n = sn + remsum + (P->RHO + 0.016f) * (P->TP_MID - st) + P->NOFF;
    return P->NW * (logf(dens_tab(n, P)) - logf(0.16f));
}
// score() of locksteer.c over 16 views; *bad = how many score below SMIN
HD inline float score_views(const AV *v, int sn, int st, int *bad, const Params *P) {
    float sum = 0, worst = 1e9f; int nb = 0, remsum = 0;
    for (int i = 0; i < 16; i++) {
        int rem; float x = score1x(&v[i], &rem, P); remsum += rem;
        nb += x < P->SMIN; if (x < -50.0f) x = -50.0f; sum += x; if (x < worst) worst = x;
    }
    if (bad) *bad = nb;
    return sum - worst + P->W16 * (worst < -8.0f ? -8.0f : worst) + stream_term(sn, st, remsum, P);
}
HD inline float score_lock(const Lock *s, const Params *P) {
    AV v[16]; for (int i = 0; i < 16; i++) v[i] = view_of(&s->m[i], P);
    return score_views(v, s->n, s->t, 0, P);
}

// ---- locksteer.c state_key ----
HD inline uint64_t key_views(const AV *v, int sn, int t, int g, int pg, unsigned miss, unsigned badm) {
    uint64_t h = 0x9E3779B97F4A7C15ull;
#define MIXK(x) do { h ^= (uint64_t)(x); h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 31; } while (0)
    MIXK(sn); MIXK(t); MIXK(g > 511 ? 511 : g); MIXK(pg > 120 ? 120 : pg); MIXK(miss | (uint64_t)badm << 16);
    for (int i = 0; i < 16; i++) {
        const AV *a = &v[i];
        unsigned c = a->phase | (unsigned)a->k << 3 | (unsigned)a->low << 7 | (unsigned)a->bob << 8 | (unsigned)(!a->eok) << 9;
        if (a->phase == HIDE || a->phase == TELE) {
            if (a->rej) c |= 1u << 10;
            else c |= (unsigned)a->tlow << 11 | (unsigned)a->tbob << 12;
        }
        MIXK(c | (uint64_t)(uint32_t)a->next << 16);
    }
#undef MIXK
    return h | 1;
}
HD inline uint64_t state_key(const Lock *s, int t, int last, int prev, unsigned miss, unsigned badm, const Params *P) {
    AV v[16]; for (int i = 0; i < 16; i++) v[i] = view_of(&s->m[i], P);
    return key_views(v, s->n, t, t - last, t - prev, miss, badm);
}
// key- and seed-dependent noise in [0, JIT), in the spirit of locksteer.c jitter() (LOCK_JITTER)
HD inline float jitter_key(uint64_t key, const Params *P) {
    uint64_t h = key ^ P->seed * 0xD6E8FEB86659FD93ull;
    h ^= h >> 29; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 32;
    return (float)(h & 0xffff) * (P->JIT / 65536.0f);
}
