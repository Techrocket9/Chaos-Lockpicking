// Deterministic test schedules, shared by the CPU reference (ref_final.c, plain C) and the GPU program.
// gen_schedule(idx, seed, sk) fills sk with ascending, distinct updates on which a bounce draws; returns the count.
//   idx % 4 == 0  duck-or-not pattern, half the bounces draw            (updates 563 + 60k only)
//   idx % 4 == 1  duck-or-not pattern with a random share of draws
//   idx % 4 == 2  swim-timed bounces: gaps of 57..90, sometimes much longer
//   idx % 4 == 3  arbitrary updates: gaps of 1..120 (not playable; exercises the model)
#pragma once
#include <stdint.h>
#ifndef HD
#define HD
#endif
enum { SCHED_MAX = 512 };
HD static inline uint64_t sg_next(uint64_t *s) { *s ^= *s << 13; *s ^= *s >> 7; *s ^= *s << 17; return *s; }
HD static inline int gen_schedule(uint64_t idx, uint64_t seed, uint16_t *sk) {
    uint64_t s = (idx + 1) * 0x9E3779B97F4A7C15ull ^ (seed + 1) * 0xD6E8FEB86659FD93ull;
    if (!s) s = 1;
    sg_next(&s); sg_next(&s); sg_next(&s);
    int n = 0, type = (int)(idx % 4);
    if (type < 2) {
        unsigned dens = 128;
        if (type == 1) dens = (unsigned)(sg_next(&s) >> 24) % 257;
        for (int k = 0; k < 160; k++) { unsigned v = (unsigned)(sg_next(&s) >> 24) % 256; if (v < dens) sk[n++] = (uint16_t)(563 + 60 * k); }
    } else if (type == 2) {
        int t = 469 + (int)((sg_next(&s) >> 24) % 200);
        while (t < 10105 && n < SCHED_MAX) {
            sk[n++] = (uint16_t)t;
            int gap = 57 + (int)((sg_next(&s) >> 24) % 34);
            unsigned lng = (unsigned)(sg_next(&s) >> 24) % 4;
            if (lng == 0) gap += (int)((sg_next(&s) >> 24) % 300);
            t += gap;
        }
    } else {
        int t = 469 + (int)((sg_next(&s) >> 24) % 100);
        while (t < 10105 && n < SCHED_MAX) { sk[n++] = (uint16_t)t; t += 1 + (int)((sg_next(&s) >> 24) % 120); }
    }
    return n;
}
// One record per schedule in the final-state files written by ref_final.c and by `lockgpu validate`.
typedef struct { unsigned char lock[520]; uint8_t kills_strict, kills_ext; uint16_t nsk; } FinalRec;
