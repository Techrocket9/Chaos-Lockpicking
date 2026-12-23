/* hit.h: the hit phase of 3V8-C74-BMF's chamber (after every actor's update of a frame: hit boxes are rebuilt from
   the final positions, pairs that overlap get their callbacks). It decides WHICH event happens to WHOM; the effects
   are the parts' own functions (bob.h bob_ev_side_throw, item.h item_ev_enemy_bounce / the checker's ev_side_throw,
   claw.h claw_hit_test). See hit.md. C99 / C++, header only, no allocation, no written globals. -ffp-contract=off. */
#ifndef HIT_H
#define HIT_H
#include <stdint.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ---- a hit box (collider: +0x60 offset, +0x68 half size, +0x74 kind, +0x80 mask, box at +0x1b8) [G] ---- */
typedef struct HitBox {
    float x0, y0, x1, y1;      /* the box: centre - half, centre + half (centre = position + offset), float32 */
    float hw, hh;
    int32_t kind;              /* +0x74 */
    uint64_t mask;             /* +0x80: the kinds it meets */
    int32_t owner;             /* the caller's id (serial) */
    float cx, cy;              /* (acc8) the owner's position + the collider's offset (+0x60/+0x64) as the touch rules read it:
                                  main+0x11ff860 at 0x1202678..0x1202714 adds the offset to actor +0x230/+0x234; the box's
                                  (x0 + x1) * 0.5 (main+0xe28e20's centre) can differ from it in the last bit */
} HitBox;
static inline void hit_box(HitBox *b, float x, float y, float ox, float oy, float hw, float hh, int kind, uint64_t mask, int owner) {
    float cx = x + ox, cy = y + oy;
    b->x0 = cx - hw; b->y0 = cy - hh; b->x1 = cx + hw; b->y1 = cy + hh; b->hw = hw; b->hh = hh;
    b->kind = kind; b->mask = mask; b->owner = owner; b->cx = cx; b->cy = cy;
}
/* the chamber's boxes [G for each kind of actor; read from the dumps, the colliders' own fields] */
#define HIT_K_ENEMY   3
#define HIT_K_CARRIER 15
#define HIT_K_ITEM    19
static inline void hit_box_carrier(HitBox *b, float x, float y, int id) { hit_box(b, x, y, 0.0f, 8.0f, 8.0f, 6.0f, 15, 0x108342full, id); }   /* actor+0x2c58, callback 0x136b990 */
static inline void hit_box_spring(HitBox *b, float x, float y, int id)  { hit_box(b, x, y, 0.0f, 6.0f, 8.0f, 4.0f, 19, 0x168900full, id); }   /* +0x24f8, callback 0x136a850 */
static inline void hit_box_pswitch(HitBox *b, float x, float y, int id) { hit_box(b, x, y, 0.0f, 8.0f, 8.0f, 7.0f, 19, 0x1e8900full, id); }   /* +0x2488, callback 0x136b060 */
static inline void hit_box_bobomb(HitBox *b, float x, float y, int id)  { hit_box(b, x, y, 0.0f, 8.0f, 8.0f, 8.0f, 3, 0x1c8d04full, id); }    /* +0x1748, callback 0x11ff860 */
/* the same collider of an exploding Bob-omb: with +0x52c bit 1 (set at the explosion's start, main+0x1081e20, which
   also sets +0x53c = 16) its register (main+0x1208390) gives it offset (0, 8), half 18 x 18, kind 3, mask 0x10200cf
   (main+0x28fefb8; Bob-ombs only here), second kind 6, second mask 0x8000000, flags 0x211, callback main+0x1206370
   (it acts on players only: partner kind 0, 1, 2) [read]. Lifetime [read]: state 4's update main+0x1082350 runs in
   the enemy's execute, before main+0x128acc0 counts +0x53c down, and sets the delete request (+0x52, +0x31c) when it
   reads +0x53c == 0; main+0xe28af0 refuses an owner with +0x52 set. So the box meets others in the hit phases of the
   death update D through D + 16 (17), and D + 17's update deletes it.
   The knock-out [read, hit.md "An exploding Bob-omb"]: the living Bob-omb's own callback main+0x11ff860 takes the
   partner's second kind 6 (`case 6`); its two ways out (the "moving together" exception, which needs this collider's
   second kind to be 6 too, and the clear-line test main+0xd83ac0 / 0xd83c70, which needs the partner's +0x91 bit 1
   clear and its owner's +0x524 bit 4 clear) never apply to this explosion (flags 0x211: +0x91 bit 1 set; the state-4
   enter main+0x1081e20 sets +0x524 bit 4). Then the damage path: main+0x12053f0 gives damage 6 (this collider's
   +0x88 has bit 6: 0xffffddff), main+0x123a500 the reaction (state 4, +0x520 bit 10, vy 3.9; bob.md), and the
   callback disables this collider (+0xc8) for the rest of the phase. Every Bob-omb whose box overlaps is knocked out
   in the same phase (0004000001 at 2,586: 222 and 223; the blast's own callback does nothing to them). */
static inline void hit_box_blast(HitBox *b, float x, float y, int id)   { hit_box(b, x, y, 0.0f, 8.0f, 18.0f, 18.0f, 3, 0x10200cfull, id); }

/* main+0xe28af0's kind test: each one's kind is in the other's mask */
static inline int hit_meets(const HitBox *a, const HitBox *b) {
    return ((a->mask >> (b->kind & 63)) & 1u) && ((b->mask >> (a->kind & 63)) & 1u);
}
/* main+0xe28e20 (box against box): 1 if they overlap; *px, *py = a's push (half the penetration, pointing from b
   to a), which the game stores at a's collider +0xd4 + 8 * b.kind (b gets the negation). */
/* (acc17) HIT_EDGE_INCL [G, read: main+0xe28e20, decomp303/00e28e20.c l. 49-77]: the first two tests are inclusive (it
   returns 0 only when b.x0 > a.x1 or b.x1 < a.x0, and the same in y); the model had them strict. With edges exactly
   equal the centres, each (x0 + x1) * 0.5 in float32, can still be less than the summed half sizes apart, and then the
   pair meets: 3894f0001c@100 at 2,427 (runs/acc17d11_trace), springs 229 and 114 exactly 16 apart: 114's right edge
   124.334267 + 8 rounds down, so its centre is 124.334259 and the pair pushes by 3.8e-6 (+0x17a4 -+3.05e-6 in the
   dump; the model had no pair and moved 114 one unit in the last place on 2,428). */
#ifndef HIT_EDGE_INCL
#define HIT_EDGE_INCL 1
#endif
static inline int hit_overlap(const HitBox *a, const HitBox *b, float *px, float *py) {
    float ax, bx, dx, sw, ay, by, dy, sh, adx, ady;
    if (HIT_EDGE_INCL) { if (!(b->x0 <= a->x1 && a->x0 <= b->x1)) return 0; if (!(b->y0 <= a->y1 && a->y0 <= b->y1)) return 0; }
    else {
    if (!(b->x0 < a->x1 && a->x0 < b->x1)) return 0;
    if (!(b->y0 < a->y1 && a->y0 < b->y1)) return 0; }
    ax = (a->x0 + a->x1) * 0.5f; bx = (b->x0 + b->x1) * 0.5f; dx = ax - bx; sw = a->hw + b->hw;
    adx = fabsf(dx); if (!(adx < sw)) return 0;
    ay = (a->y0 + a->y1) * 0.5f; by = (b->y0 + b->y1) * 0.5f; dy = ay - by; sh = a->hh + b->hh;
    ady = fabsf(dy); if (!(ady < sh)) return 0;
    *px = (0.0f <= dx) ? (sw - adx) * 0.5f : (sw - adx) * -0.5f;
    *py = (sh - ady) * 0.5f; if (dy < 0.0f) *py = -*py;
    return 1;
}
/* the victim's gates that the chamber can reach are its own (not dead: +0x521 bit 2 = +0x520 bit 10; the caller
   passes only living Bob-ombs). The exclusion lists of 0x11ff860's common part (+0x548, the hit components' +0x2b0
   lists, +0x32c) are 0 / empty in every Bob-omb dump here; the reaction table of 0x123a500 / 0x128f790 by state was not
   read (every knock-out in the dumps came from state 0 or 12, none was refused). */
static inline int hit_bob_blast(const HitBox *blast, const HitBox *bob) { float px, py; return hit_meets(blast, bob) && hit_overlap(blast, bob, &px, &py); }

/* ---- the order of the pairs [G, read: main+0xe443c0 (the pass), 0xe2aa70 (the grid), 0xe29dd0 (which list),
   0xe2a020 / 0xe29f40 (register / unregister), 0x136baf0 / 0x136bc50 (an item's), 0x128af18 / 0x1292f28 (the
   enemy base calls them); hit.md "The order of the pairs"] ----
   Every enemy-based actor (Bob-omb, spring, P-switch, carrier) unregisters its colliders at the start of its update
   and registers them again after its collision query, so at the hit phase they are appended to the manager's list in
   the frame's update order (items and carriers by y, then the Bob-ombs 225 .. 221), each actor's in its own order.
   The pass takes the list in that order; a collider with both halves <= 16 tests, in the grid of 32 x 32 px cells
   (the cell of its centre, clamped to x 0..767, y 0..2687 in this area), the cells from cy - 1 to cy + 2 (rows,
   outer) and cx - 1 to cx + 2 (inner), each cell's colliders in the order they were placed, then is placed in its own
   cell. main+0xe28af0(this one, the placed one): this one's callback first. Larger colliders (the explosion box) go
   to a quadtree placed in list order, and every small one tests it after all small pairs (its own callback first).
   hit_pair_key: for two small colliders at list places ip < is (is = the later one), a key that sorts the calls in
   the game's order; the call is (later, earlier). */
static inline int hit_cell_x(const HitBox *b) { float c = (b->x0 + b->x1) * 0.5f, f = c <= 767.0f ? c : 767.0f; f = 0.0f <= c ? f : 0.0f; return (int)(f / 32.0f); }
static inline int hit_cell_y(const HitBox *b) { float c = (b->y0 + b->y1) * 0.5f, f = c <= 2687.0f ? c : 2687.0f; f = 0.0f <= c ? f : 0.0f; return (int)(f / 32.0f); }
static inline uint64_t hit_pair_key(const HitBox *later, int is, const HitBox *earlier, int ip) {
    int dx = hit_cell_x(earlier) - hit_cell_x(later) + 1, dy = hit_cell_y(earlier) - hit_cell_y(later) + 1;
    if (dx < 0 || dx > 3 || dy < 0 || dy > 3) return ~0ull;          /* not scanned (cannot overlap anyway) */
    return ((uint64_t)(uint32_t)is << 32) | ((uint64_t)(dy * 4 + dx) << 16) | (uint64_t)(uint32_t)ip;
}

/* ---- the carrier's list of things it will not throw (+0x16d0: 10 handles, timers +0x1720) [G, read: main+0x13db390,
   the carrier top shape's owner callback, and the carrier's update main+0x13da5d0; checked] ----
   Only a **spring (profile 48) or another carrier (70)** whose +0x2b8 != 1 goes in the list: P-switches and Bob-ombs
   never do (the callback tests the other's profile id at +0x40). It runs in the other's own collision, when its feet
   meet the carrier's top: if the thing is in a slot that slot's timer becomes 10, otherwise the first empty slot
   (lowest index) takes it with timer 10; with all ten full nothing happens. The carrier's update, after its base
   update (movement and collision), counts every timer that is not 0 down by one and empties a slot whose timer is
   (or reaches) 0. So a spring that updates before the carrier in the frame shows 9 at the end of it, one after shows
   10. The throw test only asks whether the handle is in a slot. */
typedef struct HitSlots { int32_t id[10]; int32_t tm[10]; } HitSlots;
static inline int hit_slots_listed(int prof, int b2b8) { return (prof == 48 || prof == 70) && b2b8 != 1; }
static inline void hit_slots_step(HitSlots *s) {        /* in the carrier's update, after its movement */
    for (int k = 0; k < 10; k++) { if (s->tm[k] == 0 || --s->tm[k] == 0) s->id[k] = 0; }
}
static inline void hit_slots_touch(HitSlots *s, int id) {   /* id's feet meet the carrier's top (only if hit_slots_listed) */
    int f = -1;
    for (int k = 0; k < 10; k++) if (s->id[k] == id) { s->tm[k] = 10; return; }
    for (int k = 0; k < 10; k++) if (!s->id[k]) { f = k; break; }
    if (f >= 0) { s->id[f] = id; s->tm[f] = 10; }
}
static inline int hit_slots_has(const HitSlots *s, int id) { for (int k = 0; k < 10; k++) if (s->id[k] == id) return 1; return 0; }

/* ---- the carrier's springy side (callback main+0x136b990 = 0x13dbc40, then the other's vtable +0x1e8 =
   main+0x128cae0 "can it be thrown", then +0x1e0, the throw) [G, read; checked: 384 of 384 throws in the six trials (with the list from the dump),
   no false one, directions all right but one] ----
   What the thrown one must show (its values after its own update of this frame): */
typedef struct HitThrowee {
    float x, x_prev;           /* +0x230, +0x304 */
    int32_t state;             /* +0x400 (not 14) */
    int32_t t2e4;              /* +0x2e4 before the hit phase (after its own update's countdown): must be 0 */
    int32_t tc38;              /* +0xc38 likewise: while > 0 it is not thrown again in the direction it moves */
    uint32_t f520, f524, f528, f52c;
} HitThrowee;
/* carrier: its box; other: the thing's box (item or Bob-omb). Returns 1 if the carrier throws it; *left = 1 for
   "thrown to the left" (bob_ev_side_throw's dir = 1). */
/* (acc12) carrier_first: the carrier's collider is the earlier in the hit phase's lists, so the pair is
   main+0xe28af0(other, carrier) and the carrier's push at +0xd4 + 8 * kind is the negation of the other's (main+0xe28e20:
   the sign of A's centre minus B's goes to A). It matters only when the centres are equal: then A's push is +, and the
   carrier (B) gets - and throws to the right (main+0x13dbc40's side = push >= 0). True for a Bob-omb (always later) and a
   loose coin (list +0x28, tested after the main pass); for an item, when the carrier updated first this frame. */
static inline int hit_carrier_throw(const HitBox *carrier, const HitBox *other, const HitSlots *slots, const HitThrowee *o, int *left, int carrier_first) {
    float px, py, sg;
    if (!hit_meets(carrier, other)) return 0;
    if (carrier_first) { if (!hit_overlap(other, carrier, &px, &py)) return 0; px = -px; }
    else if (!hit_overlap(carrier, other, &px, &py)) return 0;
    if (px <= 9.99999975e-06f && -9.99999975e-06f <= px) return 0;    /* (constants main+0x2318cf4 / 0x2318820) */
    *left = (0.0f <= px);                     /* the carrier is right of it: thrown left (carrier state 8 not handled) */
    if (o->t2e4 != 0) return 0;
    /* main+0x128cae0 */
    if (o->state == 14 || (o->f524 & 0x10u) || (o->f528 & 0x100000u) || (o->f524 & 0x20000000u) || (o->f520 & 0x400u) || (o->f52c & 0x40000000u)) return 0;
    if (o->tc38 > 0) { sg = *left ? -1.0f : 1.0f; if (0.0f < sg * (o->x - o->x_prev)) return 0; }
    if (slots && hit_slots_has(slots, other->owner)) return 0;
    return 1;
}

/* ---- an item against an enemy (the P-switch's callback main+0x136b060 = 0x13ea980 -> main+0x135d100 -> vtable
   +0x688 = main+0x135b980 -> +0x690 = main+0x135ba30 -> main+0x135c250) [G, read; checked: 141 of 141 bounces in the
   six trials, variant right in all, 1 false (see hit.md)] ----
   Returns 0 nothing, 1 the "top" variant (item_ev_enemy_bounce(it, enemy_x, strong, 0, 0)), 2 the "side" variant
   (item_ev_enemy_bounce(..., side = 1)); *strong as main+0x135d100 decides it. The enemy's +0x2e0 is set by the
   caller: side -> 15, top -> 25 when it was 0. */
typedef struct HitBouncer {   /* the item */
    int32_t prof;             /* 48 spring (never: its +0x6e8 object's mode stays 0), 49 P-switch */
    int32_t box_mode;         /* item.h's box_mode: must be 1 (box off) */
    float y;
    int32_t state;
    uint32_t f524; uint8_t d25;
} HitBouncer;
typedef struct HitEnemy {
    float y, vy; uint32_t f524; uint8_t b536;
    int32_t t2e0;             /* +0x2e0 before the hit phase */
} HitEnemy;
static inline int hit_item_enemy(const HitBox *item, const HitBox *enemy, const HitBouncer *it, const HitEnemy *e, int *strong) {
    float px, py, d, th, ax, ay;
    int rising;
    if (!hit_meets(item, enemy) || !hit_overlap(item, enemy, &px, &py)) return 0;
    if (it->prof != 49 || it->box_mode != 1) return 0;
    if ((it->f524 & 0x8000u) || it->d25) return 0;
    rising = (e->f524 & 0x6000u) && e->vy < 0.0f;              /* (the enemy's vtable +0x540 / +0x548 return 0 here) */
    if (rising) { if (e->y < it->y) return 0; th = 1.0f; } else { if (it->y < e->y) return 0; th = 4.0f; }
    d = fabsf(it->y - e->y); if (!(th < d)) return 0;
    {   int s5 = it->state - 5; if (s5 >= 0 && s5 < 10 && ((0x369u >> s5) & 1u)) return 0; }
    if (e->b536 & 0x18u) return 0;
    *strong = rising;
    ax = fabsf(px); ay = fabsf(py);
    if (ax <= ay) { if (0.5f <= ax && e->t2e0 == 0) return 2; return 0; }
    if (py < 0.0f && ay < 5.0f) return 0;
    *strong = 0;                                               /* (this path passes w1 = 0) */
    return 1;
}

/* ---- two springs (the spring's callback main+0x136a850, for a partner whose collider kind is 19 and whose owner is
   a spring, profile 0x30) [G, read; checked: 214 of 214 pushes, values bit-exact, none false] ----
   Each spring's callback runs once per pair, and each adds to BOTH springs' +0x17a4 its own collider's push * 0.4
   (main+0x2319274): +0x17a4 = (0 + px * 0.4) + px * 0.4 for the spring whose push is px. Needs both springs'
   +0x17ac set (in a spring's update: on the ground, its chosen feet record valid and not on a shape of type
   0x2869eb8; taken from the update) and neither in state 1. (With several partners in one frame the order of the
   additions follows the pair order, which is not modelled.) Returns 1 and adds to *a17a4, *b17a4. */
static inline int hit_spring_spring(const HitBox *a, const HitBox *b, int a17ac, int b17ac, int astate, int bstate, float *a17a4, float *b17a4) {
    float px, py;
    if (!hit_meets(a, b) || !hit_overlap(a, b, &px, &py)) return 0;
    if (!a17ac || !b17ac || astate == 1 || bstate == 1) return 0;
    *a17a4 = *a17a4 + px * 0.4f; *b17a4 = *b17a4 + -px * 0.4f;      /* a's callback */
    *b17a4 = *b17a4 + -px * 0.4f; *a17a4 = *a17a4 + px * 0.4f;      /* b's callback */
    return 1;
}

/* ---- a Bob-omb meeting another Bob-omb (the Bob-omb's callback main+0x11ff860, the walking enemy's "turn" part
   near 0x1202658) [G, read in part; checked: 2584 of 2584 in the six trials, 4 false (below)] ----
   For `me` against `other` (each Bob-omb's callback runs, so call it both ways): sets +0x528 bit 27 (bob.h
   bob_ev_touch_enemy: it turns on its next update) when its |vx| > 0.001 (main+0x2319504), the vertical push is at
   least 4 (they overlap side by side), |push x| >= 0.1 (main+0x2318b04), the other's centre is at least 0.01
   (main+0x2319308) away in x, on the side it faces, and the push is against its facing. me_face: +1 facing right
   (+0x26c == 0), -1 left. A Bob-omb the carrier throws in the same phase: test it with the facing the throw gives
   it (29 of 33 seen; the other 4 show no bit, the pair order: hit.md). The second rule of that code (both at the same place within 0.01, moving the same
   way, timer +0x2a8 of its hit component, sets bit 30 too) was not met. */
/* the second rule of the same callback (main+0x11ff860 near 0x1202700), reached when the first does not set the bit:
   both centres within 0.01 (main+0x2319308) in x and in y, its hit component's timer +0x2a8 at 0, both moving the
   same way (vx product > 0) and facing the same way: then, unless it or the other already has +0x528 bit 30 (set by
   this rule in this phase), bits 27 and 30; and the timer = 8 either way. Returns 1 when the rule applies (the caller
   keeps bit 30 and the timer). [G, read; seen once: 0000006040 Bob-ombs 222 / 225 at 2,940] */
static inline int hit_bob_same_place(const HitBox *me, const HitBox *other, float me_vx, float other_vx, int me_dir, int other_dir, int t2a8) {
    float px, py, dcx, dcy;
    if (!hit_meets(me, other) || !hit_overlap(me, other, &px, &py)) return 0;
    dcx = other->cx - me->cx;       /* (acc8: position + offset, main+0x12026b0 / 0x1202714; was the boxes' middles) */
    dcy = other->cy - me->cy;
    return fabsf(dcx) < 0.01f && fabsf(dcy) < 0.01f && t2a8 == 0 && 0.0f < other_vx * me_vx && me_dir == other_dir;
}
#ifndef HIT_TOUCH_PUSHY
#define HIT_TOUCH_PUSHY 0
#endif
static inline int hit_bob_bob(const HitBox *me, const HitBox *other, float me_vx, float me_face) {
    float px, py, dcx;
    if (!hit_meets(me, other) || !hit_overlap(me, other, &px, &py)) return 0;
    /* main+0x11ff860 l. 1202..1326 [read 2026-11-15, hit2]: nothing unless |vx| > 0.001 (main+0x2319504). Outside the
       3D World style (the branch with the team test, the two rider lists and the vertical push >= 4) the vertical
       test is the box bottoms within 8: |own bottom - other bottom| < 8 (own +0x52c bit 7 would compare the tops:
       never here). (Differs from "|push y| >= 4" only at |dy| == 8 exactly.) HIT_TOUCH_PUSHY=1: the old test. */
    if (!(0.001f < fabsf(me_vx))) return 0;
    if (HIT_TOUCH_PUSHY) { if (!(4.0f <= fabsf(py))) return 0; }
    else { float d = me->y0 - other->y0; if (!(fabsf(d) < 8.0f)) return 0; }
    dcx = other->cx - me->cx;   /* (acc8, read in the instructions: main+0x1202678..0x12026b0 computes (other +0x230 + its
                                   collider +0x60) - (own +0x230 + own +0x60); the boxes' middles ((x0 + x1) * 0.5) can be one ulp
                                   off: 0800000000 at 3,861, 221 at 59.41, 222 at 59.4: 0.0099983 against 0.010002) */
    return 0.1f <= fabsf(px) && 0.01f <= fabsf(dcx) && px * me_face < 0.0f && 0.0f < dcx * me_face;
}

/* ---- the claw's line of sight (claw.md "Can it be taken": main+0xd84ff0 -> the course segment query main+0xe2d2e0
   from the item's centre (x, y + 8) to the hand with mask = 1 hand right / 2 left / 4 above / 8 below) against the
   actors' one-way faces [G, read in part (solid.md: a face stops only sensors moving into it); checked: the 14
   candidates claw.h set and the game did not are all blocked by a carrier's left face, the 3 the game set with a
   carrier near are not blocked] ----
   A face blocks the segment when the segment crosses it and the segment's direction has the bit of the face:
   a left-looking face (x = const, stops things moving right: the carrier's left side x - 4, y .. y + 16; a P-switch
   box's left face) needs mask bit 1; a right-looking face (the carrier's right side x + 4; box right face) bit 2;
   a top (stops things moving down: carrier x - 7 .. x + 7 at y + 16, spring x -+ 8 at y + 13.5 - press, P-switch x -+ 8
   at y + 16, box top) bit 8; a box's bottom face bit 4. Tiles: not in this function (the chamber's interior has none
   between a claw and an item). The crossing is computed in float with the segment's parameter (not the game's
   ray code: an exact grazing crossing may differ). */
typedef struct HitFace { float a, b0, b1; int vertical; uint32_t dirbit; } HitFace;  /* vertical: x = a, y in b0..b1; else y = a, x in b0..b1 */
static inline int hit_los_mask(float cx, float cy, float hx, float hy) {
    return (hx > cx ? 1 : 0) | (hx < cx ? 2 : 0) | (hy > cy ? 4 : 0) | (hy < cy ? 8 : 0);
}
static inline int hit_los_blocked(float cx, float cy, float hx, float hy, const HitFace *f, int nf) {
    int m = hit_los_mask(cx, cy, hx, hy);
    for (int i = 0; i < nf; i++) {
        float u, c;
        if (!(m & (int)f[i].dirbit)) continue;
        if (f[i].vertical) {
            if (hx == cx || (cx - f[i].a) * (hx - f[i].a) > 0.0f) continue;
            u = (f[i].a - cx) / (hx - cx); c = cy + u * (hy - cy);
        } else {
            if (hy == cy || (cy - f[i].a) * (hy - f[i].a) > 0.0f) continue;
            u = (f[i].a - cy) / (hy - cy); c = cx + u * (hx - cx);
        }
        if (f[i].b0 <= c && c <= f[i].b1) return 1;
    }
    return 0;
}
/* a carrier's three faces (its sides: solid.md's SolidSide, its top) */
static inline int hit_faces_carrier(HitFace *f, float x, float y) {
    f[0].a = x - 4.0f; f[0].b0 = y; f[0].b1 = y + 16.0f; f[0].vertical = 1; f[0].dirbit = 1;
    f[1].a = x + 4.0f; f[1].b0 = y; f[1].b1 = y + 16.0f; f[1].vertical = 1; f[1].dirbit = 2;
    f[2].a = y + 16.0f; f[2].b0 = x - 7.0f; f[2].b1 = x + 7.0f; f[2].vertical = 0; f[2].dirbit = 8;
    return 3;
}

/* ---- a spring's rider search (main+0x13b9a50, in the spring's own update before its base update; not the hit phase
   but the same kind of decision) [G, read; checked: 243 of 244 holds in the six trials, the other one hidden by a
   carrier's throw in the same frame] ----
   A candidate is a thing whose feet were on this spring's top at its last collision (its chosen feet record's owner
   is the spring: the things that update after the spring in the frame, which every rider does, since it stands
   higher, and every Bob-omb). It is added (and gets the hold, vtable +0x1c0) when: an item (type 0, 2, 4) with
   vy <= 0; an enemy (type 3, 5) with vy <= 0, +0x520 bit 10 clear, (+0x524 & 0x10400010) == 0 (the code's segment
   test main+0xd83ac0 between the two centres and the +0x32c test were not needed here); and it is not held already
   (+0x524 bit 19: vtable +0x1d0). Returns 1 to add it (count it in item_spring_press's `found`). */
/* hit_spring_list(): whether it goes into the spring's rider list (+0x16e0, count +0x16d0: `found` for
   item_spring_press) - **also when another spring holds it already** (main+0x13b9a50 adds it, then calls the hold
   +0x1c0 only if +0x1d0 "held" says no; so one rider can be in two springs' lists and the first of them to launch
   throws it: 1001000041 Bob-omb 222 at 3,963, held by 238, launched by 108). hit_spring_rider(): list and hold. */
static inline int hit_spring_list(int is_enemy, float vy, uint32_t f520, uint32_t f524) {
    if (0.0f < vy) return 0;
    if (is_enemy && ((f520 & 0x400u) || (f524 & 0x10400010u))) return 0;
    return 1;
}
static inline int hit_spring_rider(int is_enemy, float vy, uint32_t f520, uint32_t f524) {
    return hit_spring_list(is_enemy, vy, f520, f524) && !(f524 & 0x80000u);
}

#ifdef __cplusplus
}
#endif
#endif
