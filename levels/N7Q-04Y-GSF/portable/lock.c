/* N7Q-04Y-GSF as a portable lock model (tools/lock.h): the model of ../locksim.c, for any processor or graphics card.
   An input is 160 bits, bit k set = hold DOWN on bounce k. The score is how many of the 16 Magikoopas are killed at
   the event (the extended kill rule, KILL_EXT = 1 there, which the game confirmed); 15 opens the lock. lock_input() is a plain random input per index: good for measuring the odds, not for
   finding a win (that took steering, ../gpu/). Check: lock_search.py --check, and test.py here against ../locksim.c. */
#include "lock.h"
#define LOCK_WORDS 5
#define LOCK_UPDATES 9636          /* 469 .. 10104 */
#define LOCK_WIN 15
#define LOCK_NEAR 9
enum { T0 = 468, BOUNCE0 = 563, BOUNCE_DT = 60, PERIODIC0 = 615, PERIODIC_DT = 190, EVENT = 10105, NBITS = 160 };
enum { SHOT, POST, PREPICK, HIDE, TELE, ATTACK };
TABLE float FLOORS[11] = {16.0f, 31.95f, 47.95f, 64.0f, 80.0f, 96.0f, 112.0f, 128.0f, 143.95f, 159.95f, 176.0f};
TABLE float START_X[16] = {840.0f, 856.0f, 872.0f, 888.0f, 904.0f, 920.0f, 936.0f, 952.0f, 968.0f, 984.0f, 1016.0f, 1032.0f, 1048.0f, 1064.0f, 1080.0f, 1112.0f};
TABLE uint8_t DOT[11][2] = {{53,2},{58,4},{67,5},{55,7},{62,7},{59,8},{65,8},{51,9},{53,10},{59,10},{64,10}};

typedef struct { float x, y, cx, cy; int32_t next, enter, phase, k; } Kameck;
typedef struct { int32_t t; Dice d; Kameck m[16]; } Lock;

FN void lock_input(uint64_t index, uint32_t *in) { for (int i = 0; i < LOCK_WORDS; i++) in[i] = mix32((index * 8u + (uint64_t)i + 1u) * (uint64_t)0x9E3779B97F4A7C15); }

FN void pick(Lock *s, Kameck *a, uint32_t v1, int clamp_hi) {
    float dk = (float)a->k * ((v1 & 1) ? -16.0f : 16.0f);
    float pm = (dice(&s->d) & 1) ? 8.0f : -8.0f;
    float jit = dice_f01(dice(&s->d)) * 8.0f + -4.0f;
    float h = dice_f01(dice(&s->d)) * 160.0f + -80.0f;
    if (h < -80.0f) h = -80.0f;
    if (clamp_hi && h > 80.0f) h = 80.0f;
    a->k = a->k + 1 < 10 ? a->k + 1 : 0;
    a->cx = 944.0f + dk + pm + jit; a->cy = 108.0f + h;
}
FN int land(Kameck *a) {
    int r = 10;
    if (a->cx < 816.0f) return 0;
    while (r >= 0 && FLOORS[r] > a->cy) r--;
    if (r < 0) return 0;
    a->x = a->cx; a->y = FLOORS[r]; return 1;
}
FN void lock_start(Lock *s, const uint32_t *in) {
    (void)in; dice_seed1(&s->d);
    for (int i = 0; i < 16; i++) {
        Kameck *a = &s->m[i];
        a->x = a->cx = START_X[i]; a->y = a->cy = 16.0f;
        dice_skip(&s->d, 3);
        a->k = (int)(dice_f01(dice(&s->d)) * 9.0f);
        a->phase = SHOT; a->enter = T0; a->next = T0 + (int)(30.0f * dice_f01(dice(&s->d)) + 50.0f) + 98;
    }
    dice_skip(&s->d, 105); s->t = T0 + 1;
}
FN void step_actor(Lock *s, Kameck *a) {
    int t = s->t, low = a->y < 40.0f, tries = 0;
    switch (a->phase) {
    case SHOT: dice(&s->d); a->phase = POST; a->next = t + (low ? 46 : 30); break;
    case POST: a->phase = PREPICK; a->next = t + (int)(30.0f * dice_f01(dice(&s->d)) + 30.0f) + 1; break;
    case PREPICK: { uint32_t v = dice(&s->d); pick(s, a, v, 0); } a->phase = HIDE; a->next = t + 10; break;
    case HIDE: a->phase = TELE; a->next = t + 60 + (int)(dice(&s->d) >> 28) - 1; break;
    case TELE:
        while (!land(a)) {
            uint32_t v = dice(&s->d);
            if (++tries > 7) { a->k = (int)(((uint64_t)v * (uint64_t)a->k) >> 32); a->next = t + 60 + (int)(dice(&s->d) >> 28) - 1; return; }
            pick(s, a, v, 1);
        }
        { uint32_t v = dice(&s->d); pick(s, a, v, 0); }
        a->phase = ATTACK; a->next = t + 10; break;
    case ATTACK: a->phase = SHOT; a->enter = t; a->next = t + (int)(30.0f * dice_f01(dice(&s->d)) + 50.0f) + (low ? 11 : 0); break;
    }
}
FN void lock_run(Lock *s, const uint32_t *in, int n) {
    int until = s->t + n; if (until > EVENT) until = EVENT;
    for (; s->t < until; s->t++) {
        int t = s->t;
        if (t >= BOUNCE0 && (t - BOUNCE0) % BOUNCE_DT == 0) { int k = (t - BOUNCE0) / BOUNCE_DT; if (!(k < NBITS && (in[k >> 5] >> (k & 31) & 1u))) dice(&s->d); }
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) dice_skip(&s->d, 3);
        for (int i = 15; i >= 0; i--) if (s->m[i].next == t) step_actor(s, &s->m[i]);
    }
}
FN uint32_t lock_score(const Lock *s) {
    uint32_t n = 0;
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &s->m[i];
        int c = (int)(a->x / 16.0f), r = (int)(a->y / 16.0f + 0.5f), hit = 0;
        if (!(a->phase == SHOT || a->phase == POST || a->phase == PREPICK) || a->enter > EVENT - 5) continue;
        if (a->phase == PREPICK && a->next <= EVENT) continue;
        for (int j = 0; j < 11; j++) hit |= DOT[j][0] == c && DOT[j][1] == r;
        hit |= (c == 59 && r == 4) || (c == 55 && r == 8);            /* two cells that touch a Bob-omb's */
        for (int j = 0; j < 11; j++) if (DOT[j][1] == r) { float dx = a->x - (16.0f * (float)DOT[j][0] + 8.0f); hit |= dx <= 13.0f && dx >= -13.0f; }
        n += (uint32_t)hit;
    }
    return n;
}
