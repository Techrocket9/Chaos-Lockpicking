// Compact search state for the duck-or-not frontier: everything the future of the lock depends on, and nothing else.
//
// locksteer.c's state_key() already says which parts of a Lock matter: a Magikoopa's exact position only matters as
// "under water or not" and "kill position or not", and a picked target only as rejected / under water / kill
// position. A CState stores exactly those bits (for both kill rules), so a state is 92 bytes instead of 532 and a
// 12 GB card holds tens of millions of them. The floats are still computed, by the same pick_raw()/land_raw() as the
// full model, at the moment a target is picked; only their classification is kept.
// `selftest` in lockgpu.cu checks, stage by stage, that this model and the full one agree.
#pragma once
#include "lockmodel.h"

// actor word: bits 0-15 next | 16-18 phase | 19-22 k | 23 under water | 24 kill (strict) | 25 kill (extended)
//             | 26 became visible too late (enter > EVENT - 5) | 27 target rejected | 28 target under water
//             | 29 target kill (strict) | 30 target kill (extended).   Target bits are 0 outside HIDE / TELE.
struct CState {
    uint32_t a[16];
    uint16_t n, miss, badm, spare;      // stream position; stage-2 masks (walk()'s miss and badm);
                                        // spare (statistics only): bits 0-8 stream index of the first final pick minus 7936
                                        // (0: none yet), bits 9-13 final picks made so far
    uint32_t hist[5];                   // bit k set: bounce k (update 563 + 60k) draws
};

HD inline uint32_t c_target_bits(uint32_t w, float cx, float cy, const Params *P) {
    w &= ~(15u << 27);
    float x, y;
    if (!land_raw(cx, cy, &x, &y)) return w | 1u << 27;
    return w | (uint32_t)(y < 40.0f) << 28 | (uint32_t)strict_pos(x, y, P) << 29 | (uint32_t)ext_pos(x, y, P) << 30;
}
HD inline uint32_t c_pack(const Kameck *a, const Params *P) {
    uint32_t w = ((uint32_t)a->next & 0xffffu) | (uint32_t)a->phase << 16 | (uint32_t)a->k << 19 | (uint32_t)(a->y < 40.0f) << 23
               | (uint32_t)strict_pos(a->x, a->y, P) << 24 | (uint32_t)ext_pos(a->x, a->y, P) << 25 | (uint32_t)(a->enter > EVENT - 5) << 26;
    if (a->phase == HIDE || a->phase == TELE) w = c_target_bits(w, a->cx, a->cy, P);
    return w;
}
HD inline AV c_view(uint32_t w, const Params *P) {
    AV v; int e = P->KILL_EXT != 0;
    v.next = (int32_t)(w & 0xffffu); v.phase = (uint8_t)(w >> 16 & 7); v.k = (uint8_t)(w >> 19 & 15); v.low = (uint8_t)(w >> 23 & 1);
    v.bob = (uint8_t)(w >> (24 + e) & 1); v.eok = (uint8_t)!(w >> 26 & 1); v.rej = (uint8_t)(w >> 27 & 1); v.tlow = (uint8_t)(w >> 28 & 1);
    v.tbob = (uint8_t)(w >> (29 + e) & 1);
    return v;
}

// step_actor() of locksim.c on an actor word
HD inline void c_step_actor(uint32_t *wp, int *n, int t, const uint32_t *R, const Params *P) {
    uint32_t w = *wp; int phase = (int)(w >> 16 & 7), k = (int)(w >> 19 & 15), low = (int)(w >> 23 & 1), next = 0;
    switch (phase) {
    case SHOT: (*n)++; phase = POST; next = t + (low ? 46 : 30); break;
    case POST: phase = PREPICK; next = t + (int)(30.0f * f01(R[(*n)++]) + 30.0f) + 1; break;
    case PREPICK: { uint32_t v = R[(*n)++]; float cx, cy; pick_raw(n, &k, v, 0, R, &cx, &cy); w = c_target_bits(w, cx, cy, P); phase = HIDE; next = t + 10; break; }
    case HIDE: phase = TELE; next = t + 60 + (int)(R[(*n)++] >> 28) - 1; break;
    case TELE: {
        int tries = 0, failed = 0;
        while (w >> 27 & 1) {
            uint32_t v = R[(*n)++];
            if (++tries > 7) { k = (int)(uint8_t)(((uint64_t)v * (uint64_t)k) >> 32); next = t + 60 + (int)(R[(*n)++] >> 28) - 1; failed = 1; break; }
            float cx, cy; pick_raw(n, &k, v, 1, R, &cx, &cy); w = c_target_bits(w, cx, cy, P);
        }
        if (!failed) {
            w = (w & ~(7u << 23)) | (w >> 28 & 1) << 23 | (w >> 29 & 1) << 24 | (w >> 30 & 1) << 25;      // it stands on its target
            w &= ~(15u << 27);
            uint32_t v = R[(*n)++]; float cx, cy; pick_raw(n, &k, v, 0, R, &cx, &cy);                      // made and never used
            phase = ATTACK; next = t + 10;
        }
        break;
    }
    default: phase = SHOT; w = (w & ~(1u << 26)) | (uint32_t)(t > EVENT - 5) << 26; next = t + (int)(30.0f * f01(R[(*n)++]) + 50.0f) + (low ? 11 : 0); break;
    }
    *wp = (w & 0xff800000u) | ((uint32_t)next & 0xffffu) | (uint32_t)phase << 16 | (uint32_t)k << 19;
}

HD inline int c_next_event(const CState *c, int tnow) {
    int t = 1 << 30;
    for (int i = 0; i < 16; i++) { int nx = (int)(c->a[i] & 0xffffu); if (nx < t) t = nx; }
    int p = tnow <= PERIODIC0 ? PERIODIC0 : PERIODIC0 + (tnow - PERIODIC0 + PERIODIC_DT - 1) / PERIODIC_DT * PERIODIC_DT;
    return p < t ? p : t;
}

// One update with draws (locksteer.c do_frame), plus walk()'s bookkeeping when `prune` is set.
// Returns 0 if the branch is dropped (1: two missed final picks, 2: two Magikoopas below SMIN are reported in *why).
// pst (may be null): counters, [2 * order + hit] for the final pick number `order` on this branch (0-based), [34] final
// picks left of the grid, [35] bad or late landings, [36] late picks.
HD inline int c_step_event(CState *c, int *n, int t, int prune, unsigned *miss, unsigned *badm, int *why, const uint32_t *R, const Params *P, unsigned *pst) {
    unsigned stepped = 0;
    if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) *n += 3;
    for (int i = 15; i >= 0; i--) {
        if ((int)(c->a[i] & 0xffffu) != t) continue;
        int ph = (int)(c->a[i] >> 16 & 7);
        c_step_actor(&c->a[i], n, t, R, P);
        stepped |= 1u << i;
        if (prune) {
            AV v = c_view(c->a[i], P);
            if (ph == PREPICK) {
                if (t > 10021) { *miss |= 1u << i; if (pst) pst[36]++; }
                else if (t >= 9846 && !v.rej) {
                    int np = c->spare >> 9 & 31, fi = c->spare & 511;
                    if (!fi) { fi = *n - 4 - 7936; fi = fi < 1 ? 1 : fi > 511 ? 511 : fi; }
                    if (pst) pst[2 * (np > 16 ? 16 : np) + (v.tbob ? 1 : 0)]++;
                    if (np < 31) np++;
                    c->spare = (uint16_t)(np << 9 | fi);
                    if (!v.tbob) *miss |= 1u << i;
                } else if (t >= 9846 && pst) pst[34]++;
            } else if (ph == TELE && v.phase == ATTACK && t >= 9915) {
                if (!v.bob || t > 10090) { *miss |= 1u << i; if (pst) pst[35]++; }
            } else if (ph == POST && v.next == EVENT) {     // its pick falls on the event update: it survives (kill_cell_rule)
                *miss |= 1u << i; if (pst) pst[36]++;
            }
        }
    }
    if (prune) {
        int maxfail = P->MAXFAIL;       // walk() drops at two (MAXFAIL = MAXBAD = 1)
        if (popc16(*miss) > maxfail) { *why = 1; return 0; }
        if (stepped) {
            for (int i = 0; i < 16; i++) if (stepped >> i & 1) {
                AV v = c_view(c->a[i], P);
                if (score1x(&v, 0, P) < P->SMIN) *badm |= 1u << i; else *badm &= ~(1u << i);
            }
            if (popc16(*badm) > P->MAXBAD) { *why = 2; return 0; }
        }
    }
    return 1;
}

// walk()'s starting mask: every Magikoopa that scores below SMIN now
HD inline unsigned c_bad_mask(const CState *c, const Params *P) {
    unsigned m = 0;
    for (int i = 0; i < 16; i++) { AV v = c_view(c->a[i], P); if (score1x(&v, 0, P) < P->SMIN) m |= 1u << i; }
    return m;
}

// One bounce interval: updates [T, until). `draw`: the bounce on update T draws (before anything else on T).
// The state must have every update before T done. Returns 0 if dropped.
HD inline int c_run_stage(CState *c, int T, int until, int draw, int prune, int *why, const uint32_t *R, const Params *P, unsigned *pst = 0) {
    int n = c->n; unsigned miss = c->miss, badm = c->badm;
    if (draw) n++;
    int tnow = T;
    for (;;) {
        int t = c_next_event(c, tnow);
        if (t >= until) break;
        if (!c_step_event(c, &n, t, prune, &miss, &badm, why, R, P, pst)) return 0;
        tnow = t + 1;
    }
    c->n = (uint16_t)n; c->miss = (uint16_t)miss; c->badm = (uint16_t)badm;
    return 1;
}

HD inline void c_views(const CState *c, AV *v, const Params *P) { for (int i = 0; i < 16; i++) v[i] = c_view(c->a[i], P); }
// The bounce choice does not depend on earlier bounces, so `last` and `prev` drop out of the key (gaps 0).
HD inline uint64_t c_key(const AV *v, const CState *c, int t) { return key_views(v, c->n, t, 0, 0, c->miss, c->badm); }
HD inline int c_kills(const CState *c, int ext) {
    int k = 0;
    for (int i = 0; i < 16; i++) {
        uint32_t w = c->a[i]; int ph = (int)(w >> 16 & 7);
        if (ph == PREPICK && (int)(w & 0xffffu) <= EVENT) continue;      // kill_cell_rule(): its pick is due on the event update
        k += (ph == SHOT || ph == POST || ph == PREPICK) && !(w >> 26 & 1) && (w >> (24 + (ext != 0)) & 1);
    }
    return k;
}
HD inline void c_from_lock(CState *c, const Lock *s, const Params *P) {
    c->miss = 0; c->badm = 0; c->spare = 0; for (int i = 0; i < 5; i++) c->hist[i] = 0;
    for (int i = 0; i < 16; i++) c->a[i] = c_pack(&s->m[i], P);
    c->n = (uint16_t)s->n;
}
// floats ordered as unsigned integers (NaN sorts lowest)
HD inline uint32_t f2sort(float f) {
    if (!(f == f)) f = -3.0e38f;
    union { float f; uint32_t u; } c; c.f = f;
    return (c.u & 0x80000000u) ? ~c.u : (c.u | 0x80000000u);
}
static inline float sort2f(uint32_t u) {
    union { float f; uint32_t u; } c; c.u = (u & 0x80000000u) ? (u & 0x7fffffffu) : ~u;
    return c.f;
}
