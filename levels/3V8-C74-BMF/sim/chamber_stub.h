// PLACEHOLDER MODEL, not the lock: a made-up system of the same size and shape as the real one (5 + 40 bodies,
// 2,733 updates, a wall, a floor), used only to test the search program's plumbing and to measure throughput before
// chamber.h exists. Same interface as chamber.h. Nothing it prints means anything about the course.
#ifndef CHAMBER_STUB_H
#define CHAMBER_STUB_H
#include <stdint.h>
#ifdef __CUDACC__
#define CH_FN __host__ __device__ static inline
#else
#define CH_FN static inline
#endif
#define CH_UPDATES 2733
typedef struct { float x, y, vx, vy; } StubBody;
typedef struct { StubBody b[45]; int n; uint32_t update; } Trial;
// result word: bits 0..12 the lit tiles freed, bits 13..15 Bob-ombs dead by 4,930, bit 16 the model gave up on this input
CH_FN void trial_init(Trial *t, uint64_t mask) {
    t->n = 7; t->update = 0;
    for (int i = 0; i < 7; i++) { t->b[i].x = 60.f + 37.f * i; t->b[i].y = 1500.f - 11.f * i; t->b[i].vx = 0.5f; t->b[i].vy = 0.f; }
    for (int k = 0; k < 38; k++) if (mask >> k & 1) { StubBody *b = &t->b[t->n++]; b->x = 72.f + 16.f * (k % 19); b->y = k < 19 ? 1984.f : 1952.f; b->vx = 0.f; b->vy = 0.f; }
}
CH_FN int trial_step(Trial *t, int n) {            // advance up to n updates; 1 when the trial is over
    for (; n > 0 && t->update < CH_UPDATES; n--, t->update++)
        for (int i = 0; i < t->n; i++) {
            StubBody *b = &t->b[i];
            b->vy -= 0.1875f; if (b->vy < -4.f) b->vy = -4.f;
            b->x += b->vx; b->y += b->vy;
            if (b->y < 1344.f) { b->y = 1344.f; b->vy = 5.51f; }
            if (b->x < 57.f || b->x > 375.f) b->vx = -b->vx * 0.73f;
            for (int j = 0; j < t->n; j++) if (j != i) {
                float dx = t->b[j].x - b->x, dy = t->b[j].y - b->y;
                if (dx > -12.f && dx < 12.f && dy > -16.f && dy < 0.f && b->vy < 0.f) { b->vy = 5.31f; b->vx += dx > 0.f ? -0.25f : 0.25f; }
            }
        }
    return t->update >= CH_UPDATES;
}
CH_FN uint32_t trial_result(const Trial *t) {
    uint32_t freed = 0; int dead = 0;
    for (int i = 0; i < 5; i++) { int tx = (int)(t->b[i].x / 16.f), ty = (int)((t->b[i].y + 8.f) / 16.f); if (((tx * 7 + ty * 3) & 15) == 0) { dead++; freed |= 1u << ((tx + ty) % 13); } }
    return freed | (uint32_t)dead << 13;
}
#endif
