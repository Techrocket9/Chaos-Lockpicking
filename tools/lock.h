/* What a portable lock model is written against. The same C file is compiled for the processor (any C compiler) and by
   the graphics driver itself (OpenCL C 1.2: NVIDIA, AMD, Intel, Apple), so one model runs on whatever is there.
   tools/lock_search.py runs it. A finished example: levels/N7Q-04Y-GSF/portable/lock.c.

   The model file defines
     LOCK_WORDS     32-bit words in one input                LOCK_UPDATES   updates from the start to the check
     LOCK_WIN       the score that opens the lock             LOCK_NEAR      the score worth a line in the output
     typedef struct {...} Lock;                               all of a try's state, fixed size, no pointers in it
     FN void lock_input(uint64_t index, uint32_t *in)         the index-th input of a fixed order
     FN void lock_start(Lock *s, const uint32_t *in)
     FN void lock_run(Lock *s, const uint32_t *in, int n)     n more updates (called until LOCK_UPDATES are done)
     FN uint32_t lock_score(const Lock *s)                    the score; add LOCK_GAVE_UP if a case has no rule

   Rules that keep both compilers happy: tables are TABLE at file scope (never inside a function), a pointer to one is
   TABLE_PTR; no allocation, no recursion, no library calls but fabsf sqrtf floorf fmaf; float only, never double, and
   every constant with an f; no struct with a uint64_t next to smaller fields unless you pad it by hand. */
#ifdef __OPENCL_VERSION__
#pragma OPENCL FP_CONTRACT OFF
typedef uchar uint8_t; typedef char int8_t; typedef ushort uint16_t; typedef short int16_t;
typedef uint uint32_t; typedef int int32_t; typedef ulong uint64_t; typedef long int64_t;
#define FN static
#define TABLE __constant
#define TABLE_PTR __constant
#define fabsf fabs
#define sqrtf sqrt
#define floorf floor
#define fmaf fma
#define BITS_TO_FLOAT(u) as_float((uint)(u))
#define FLOAT_TO_BITS(f) as_uint((float)(f))
#else
#include <math.h>
#include <stdint.h>
#include <string.h>
#define FN static inline
#define TABLE static const
#define TABLE_PTR const
static inline float BITS_TO_FLOAT(uint32_t u) { float f; memcpy(&f, &u, 4); return f; }
static inline uint32_t FLOAT_TO_BITS(float f) { uint32_t u; memcpy(&u, &f, 4); return u; }
#endif
#define LOCK_GAVE_UP 0x80000000u

/* the game's generator (sead::Random, xorshift128) */
typedef struct { uint32_t x, y, z, w; } Dice;
FN uint32_t dice(Dice *d) {
    uint32_t t = d->x ^ (d->x << 11); d->x = d->y; d->y = d->z; d->z = d->w;
    d->w = t ^ (t >> 8) ^ d->w ^ (d->w >> 19); return d->w;
}
FN void dice_skip(Dice *d, int n) { while (n-- > 0) dice(d); }
FN void dice_seed1(Dice *d) { d->x = 1u; d->y = 0x6C078967u; d->z = 0x714ACB41u; d->w = 0x48077044u; }   /* seed 1 */
FN float dice_f01(uint32_t v) { return BITS_TO_FLOAT(v >> 9 | 0x3f800000u) - 1.0f; }                       /* 0 <= f < 1 */
FN uint32_t mix32(uint64_t v) { v = (v ^ (v >> 30)) * (uint64_t)0xBF58476D1CE4E5B9; v = (v ^ (v >> 27)) * (uint64_t)0x94D049BB133111EB; return (uint32_t)(v ^ (v >> 31)); }
