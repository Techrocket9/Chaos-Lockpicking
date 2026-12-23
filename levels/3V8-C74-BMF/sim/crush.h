// The crush when the P-switch flips, and the lock's result (see crush.md). Part of the chamber model: plain C,
// also valid C++ (CUDA). Coins are numbered 0..14; the first 13 are the lit tiles in W_LIT's order.
#ifndef CRUSH_H
#define CRUSH_H
#include <stdint.h>
#ifndef CH_FN
#ifdef __CUDACC__
#define CH_FN __host__ __device__ static inline
#else
#define CH_FN static inline
#endif
#endif
#define CR_NCOIN 15
#define CR_ALL 0x7fffu
#define CR_LIT 0x1fffu
// tile x, y of each coin: the 13 lit ones (frozen coins under lit Bob-ombs), then the two plain coins
#define CR_COIN_TILES {{3, 88}, {4, 91}, {4, 93}, {4, 95}, {5, 90}, {5, 96}, {7, 96}, {9, 96}, {18, 84}, {18, 86}, {18, 88}, {19, 86}, {23, 86}, {5, 88}, {20, 85}}
CH_FN int cr_floor16(float v) { float f = v * 0.0625f; int i = (int)f; return i - (f < (float)i); }
CH_FN int cr_coin_at(int tx, int ty) {            // index of the coin on that tile, or -1
    const signed char T[CR_NCOIN][2] = CR_COIN_TILES;
    for (int i = 0; i < CR_NCOIN; i++) if (T[i][0] == tx && T[i][1] == ty) return i;
    return -1;
}
// Would an enemy with feet at (x, y) be crushed, given the coins still there? top: 8 (14.9 on the parachute).
CH_FN int cr_hit(float x, float y, uint32_t coins, float top) {
    float x0 = 2.0f + (x - 7.9f), x1 = (x + 7.9f) - 2.0f, h = y + 3.0f, end = y + top;
    for (;;) {
        int ty = cr_floor16(h);
        for (int tx = cr_floor16(x0); tx <= cr_floor16(x1); tx++) { int c = cr_coin_at(tx, ty); if (c >= 0 && (coins >> c & 1)) return 1; }
        if (h >= end) return 0;
        h = h + 8.0f < end ? h + 8.0f : end;
    }
}
// The explosion of a Bob-omb that died with feet at (x, y): the coins within two grid steps of its centre tile go.
CH_FN uint32_t cr_blast(float x, float y, uint32_t coins) {
    const signed char T[CR_NCOIN][2] = CR_COIN_TILES;
    int cx = cr_floor16(x), cy = cr_floor16(y + 8.0f);
    for (int i = 0; i < CR_NCOIN; i++) {
        int dx = T[i][0] - cx, dy = T[i][1] - cy; if (dx < 0) dx = -dx; if (dy < 0) dy = -dy;
        if (dx + dy <= 2) coins &= ~(1u << i);
    }
    return coins;
}
// The result word of a trial: bits 0..12 the lit tiles freed, bits 13..15 Bob-ombs dead, bit 16 the model gave up.
CH_FN uint32_t cr_result(uint32_t coins, int dead, int gaveup) { return (~coins & CR_LIT) | (uint32_t)dead << 13 | (uint32_t)(gaveup != 0) << 16; }
#endif
