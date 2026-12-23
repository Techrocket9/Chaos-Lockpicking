/* item.h: springs (profile 48) and P-switches (profile 49) loose in the chamber of 3V8-C74-BMF. See item.md for
   where each rule comes from, what is checked, and what is not handled.
   C99 / C++, header only, no allocation, no written globals. Build with -O2 -ffp-contract=off.

   An item is the game's enemy base class (the one the Bob-omb uses: main+0x128acc0, the move main+0x1290e30, the
   collision query main+0x12941e0 -> solid.h) with its own state objects. One update of an item, as far as known:
     item_step_pre()    the spring's own first part (its sideways push +0x17b0), the base's timers, the state's
                        update, the move (bob.h's move, same code)
     item_collide()     the collision query (solid.h) and what main+0x1079e20 / 0x12941e0 do with its result,
                        note blocks included (bob.h's BobBlocks: the bounce actors are shared with the Bob-ombs)
   item_step() = both, with the ride step taken from the SolidTop the item stood on.
   it->gap is set (and stays set) when something happens that the model has no rule for. */
#ifndef ITEM_H
#define ITEM_H
#include <stdint.h>
#include <math.h>
#include "solid.h"
#include "bob.h"            /* the note blocks (BobBlocks, bob_block_touch, bob_blocks_frame) and bob_dirf */

#ifdef __cplusplus
extern "C" {
#endif

#define ITEM_GAP_STATE  1u          /* a state without a rule (not 0, 12, 16) */
#define ITEM_GAP_SUB    2u          /* a sub-state without a rule */
#define ITEM_GAP_BLOCK  4u          /* a note block touched in a phase without a rule (from bob_block_touch) */
#define ITEM_GAP_HELD   8u          /* state 16 left by a rule that is not modelled */

typedef struct Item {
    int32_t  prof;                 /* 48 spring, 49 P-switch */
    uint32_t serial;
    float    x, y;                 /* +0x230 +0x234: middle of the feet */
    float    vx, vy;               /* +0x23c +0x240 */
    uint32_t dir;                  /* +0x26c: 0 right, 1 left */
    float    spd, spd_tgt;         /* +0x274 +0x278 */
    float    vmax, grav, acc;      /* +0x27c +0x280 +0x284 */
    int32_t  t2bc, t2e4;           /* +0x2bc +0x2e4 */
    float    carry;                /* +0x320 (0 in every dumped item update) */
    int32_t  carry_n;              /* +0x680 */
    float    carry_out;            /* +0x67c */
    int32_t  state, state_n;       /* +0x400 +0x404 */
    int32_t  state_prev, state_prev_n;   /* +0x408 +0x40c */
    uint32_t f520, f524, f528;     /* +0x520 +0x524 +0x528 */
    int32_t  t53c;                 /* +0x53c */
    uint64_t f658, f660;           /* +0x658 contact flags of this update, +0x660 of the one before */
    float    land_vy, ceil_vy;     /* +0x668 +0x66c */
    int32_t  tc38, tc3c;           /* +0xc38 +0xc3c */
    int32_t  t688;                 /* +0x688: 30 after a bounce off an enemy or a spring's hold, counts down */
    /* state objects (spring at actor+0x3a00 / +0x4e78 / +0x5450, P-switch at +0x3990 / +0x4e08 / +0x53e0) */
    int32_t  s0_sub, s0_n;         /* state 0: +0x28, +0x2c (always sub-state 1 here) */
    int32_t  s12_sub, s12_n;       /* state 12: 2 = SideBound */
    uint32_t s12_flags;            /* s12+0x68 */
    float    s12_t;                /* s12+0x6c */
    int32_t  s16_sub, s16_n;       /* state 16: 1 Carried, 2 WaitInAir */
    uint8_t  s16_timer;            /* s16+0x68: WaitInAir's count, 10 at its start */
    uint8_t  claw_free;            /* model: the claw let go while it touched nothing (Carried turns into WaitInAir) */
    /* spring only */
    float    push_x, push_y;       /* +0x17b0 +0x17b4: sideways push added to the position in state 0 */
    float    push_in_x, push_in_y; /* +0x17a4 +0x17a8: what the hit phase asked for (another spring overlapping) */
    float    press;                /* +0x16ac: how far the spring is pressed (0..4) */
    int32_t  sp_m;                 /* +0x17e0: the press machine's state, 1 idle, 2 pressed */
    int32_t  sp_phase, sp_wait;    /* +0x16a4 (0 going down, 1 waiting, 2 coming back up), +0x16a8 */
    uint8_t  sp_launch;            /* +0x16d8: riders found now are thrown after the base update */
    int32_t  sp_n, sp_nlast;       /* +0x16d0 riders in the list (+0x16e0, up to 20), +0x16d4 the count at the last throw */
    /* P-switch only: its solid box (actor+0xdb8) is registered exactly while box_mode == 0 */
    int32_t  box_mode;             /* +0x148 of the object at +0x6e8 (actor+0x19a0): 0 box solid, 1 not */
    uint8_t  t_d29;                /* +0xd29: updates before box_mode may change again */
    uint8_t  cfc21;                /* (acc17, in the padding) +0xcfc bit 21: a spring launched it (main+0x128c950) since its last
                                      update's end (main+0x128b250 clears it): ITEM_LAUNCH_KEEP */
    int32_t  on_spring;            /* model: the top stood on at the last update is a spring's (kind '$') */
    /* model bookkeeping (as in bob.h) */
    int32_t  on_id;                /* id of the SolidTop / SolidBox stood on at the end of the last update, -1 none */
    int32_t  feet_last;            /* the feet touched anything at the last update */
    int32_t  side_last[2];         /* what stopped the right / left sensor at the last update (SolidSide id, -2, -1) */
    float    plat_dx;              /* the sideways ride step taken in this update's move */
    uint32_t gap;
    float    gx, gy;               /* the hit point of the chosen feet record when on_id is a shape (solid_top_ride) */
    int32_t  on_box;               /* the shape stood on is on_id's SolidBox (a P-switch's box), not its SolidTop: only that
                                      shape's own update moves the rider (main+0xe2c870 / 0xe30960 check record +0x28) */
    int32_t  on_pt;                /* that feet record was pushed through (segment -1): no ride from it */
    int32_t  upd;                  /* this frame's update rank (chamber.h's rank_item; SolidSensors.upd) (collision worker) */
    int32_t  gstat1;               /* SolidHit.gstat1 of the last query (SolidSensors.gstat1) (collision worker) */
    float    qy;                   /* the y its last query ended at (collision core +0x2a8's place at the next query) */
    int32_t  feet_link;            /* its last query linked it into the feet rider list of the shape it stood on
                                      (main+0xe20230; item_feet_link): only then does that shape's update ride it */
    int32_t  hdec;                 /* its last query's SolidHit.hdec (core+0x2b8 bit 23): others' queries test its shapes
                                      even when it stands on them (main+0xe207b0) (solid2) */
    uint32_t ftop_lo, ftop_hi;     /* its last query's SolidHit.ftop (the tops any feet cast hit; the touch callbacks) (mach4) */
    float    r258;                 /* +0x258: this update's ride step in y (the preExecute's), read by main+0x1079e20's head test */
    int32_t  onme_n, onme[4];      /* set by the caller before the query: the serials of the actors whose current feet record
                                      is on one of this item's shapes (main+0x1079e20's head exception) (mach4) */
    int32_t  hown;                 /* its last query's chosen head record's owner (SolidHit.hit_owner[2]; <= 0 none): the
                                      stack bump's caller main+0x12941e0 reads that owner's feet record (acc9) */
    int32_t  cown;                 /* (acc14; was padding) the contact owner kept through a stuck query (ITEM_STUCK_OWNER):
                                      read only while +0x658 bit 38 is set */
} Item;

/* A dropped item at the end of update 2200 [C] (seen, identical in every dumped trial apart from x and the wall
   flags of the two outer columns): it rested on its ?-block (row 123 for a spring, row 121 for a P-switch) on 2197
   and 2198, fell on 2199 (t2bc = 8), and on 2200 got the block's upward 3.0 (vy = 3 - 0.1875). From 2201 on the
   model runs it. tx = tile column 4..22. dir: the direction it faces (+0x26c), set before 2197 by a rule not read
   (seen 1 for the P-switches of columns 8 and 17 and the spring of column 22, 0 elsewhere; it changes nothing the
   model computes before 4930 except the sign of the zero in +0x320). (state_n / state_prev_n are counters only:
   2200 - the update it was made.) */
static inline void item_drop_init(Item *it, int prof, int tx, uint32_t dir, uint32_t serial) {
    union { uint32_t u; float f; } c;
    for (unsigned i = 0; i < sizeof *it; i++) ((unsigned char *)it)[i] = 0;
    it->prof = prof; it->serial = serial;
    it->x = (float)(tx * 16 + 8); it->y = prof == 48 ? 1986.625f : 1954.625f; it->qy = it->y;   /* (feet_link 0: on nothing) */
    it->vx = 0.0f; it->vy = 2.8125f;
    if (prof == 49 && tx == 4) dir = 0;                    /* turned by the wall on 2199 */
    it->dir = dir; it->carry = dir ? -0.0f : 0.0f;
    it->vmax = -4.0f; it->grav = -0.1875f;
    it->t2bc = 7; it->state = 0; it->state_prev = 9; it->state_prev_n = prof == 48 ? 11 : 13;
    it->f520 = 0x80000018u;
    it->f658 = tx == 4 ? 0x1000u : tx == 22 ? 0x2000u : 0u;
    it->f660 = (prof == 49 && tx == 4) ? 0x5000u : it->f658;
    it->land_vy = -0.1875f; c.u = 0x40040000u; it->ceil_vy = c.f;     /* 2.0625 */
    it->s0_sub = 1;
    if (prof == 49) { it->box_mode = 1; it->t_d29 = 4; }   /* the box went off on 2200 */
    if (prof == 48) it->sp_m = 1;                          /* the press machine idle */
    it->on_id = -1; it->feet_last = 0;
    it->side_last[0] = tx == 22 ? -2 : -1; it->side_last[1] = tx == 4 ? -2 : -1;
}

/* sensors (collision object +0x1050, table main+0x23cef60: spring kind 1, P-switch kind 2) [G] */
static inline void item_sensors(const Item *it, SolidSensors *s) {
    s->has_g = 0; s->gx = s->gy = 0.0f; s->self_id = (int)it->serial; s->ow_margin = 1;
    s->head_hw = 4.0f; s->upd = it->upd; s->gstat1 = it->gstat1; s->place_dy = 0.0f;   /* head {-4, 4, c} */
    s->last_owner = it->on_id > 0 ? it->on_id : 0;   /* (acc7) the last feet record's owner, solid.h */
    s->head_last = it->hown > 0 ? it->hown : 0;   /* (acc16) solid_head_take */
    s->half_w = 8.0f; s->foot_w = 4.0f; s->flags = (it->prof == 48) ? 0x86000000u : 0x6000000u;   /* core+0x3b8 (seen) */
    if (it->prof == 48) { s->side_lo = 5.0f; s->side_hi = 9.0f; s->head = 12.5f; }
    else { s->side_lo = 5.0f; s->side_hi = 8.0f; s->head = 10.0f; }
}

/* ---- what a note block does to an item (vtable +0x1f0 = 0x128cd40, +0x1f8 = 0x128cd80 = 0x1290900, +0x200) ---- */
static inline void item_note_hold(Item *it) {
    if ((it->f524 & 0x401000u) != 0x1000u) { it->f524 |= 0x100000u; it->f658 |= 0xbu; }
}
static inline void item_note_launch(Item *it) {
    if (!(it->f658 & 8u)) { it->f524 &= ~0x100000u; return; }
    if (it->f524 & 0x1000u) return;
    it->f524 &= 0xffe7ffffu;
    if (it->t2bc < 6) it->t2bc = 5;
    it->f658 &= 0xfffffffffffffe30ull;
    it->vy = 5.7f;
    it->f528 |= 0x4000u;
}
static inline void item_note_release(Item *it) { it->f524 &= ~0x100000u; }

/* ---- bouncing off an enemy in the hit phase (main+0x135d100 -> vtable +0x680 / +0x688 -> +0x690 = main+0x135ba30
   -> main+0x135c250) [G]. Read; the effect is checked, the decision (which pairs, which path) is not modelled yet.
   enemy_x: the enemy's x; strong (w1): speed 1.75 instead of 0.8; keep_fall (w2): vy = min(vy, 0) instead of 1.75;
   side: the overlap was more sideways than vertical (main+0x135ba30's first path), which then sets vy = 0.8.
   Not in states 11, 13; vtable +0x5e0 returns (1, 1) for both kinds (taken, not read); +0x684 is -1 here. */
static inline int item_ev_enemy_bounce(Item *it, float enemy_x, int strong, int keep_fall, int side) {
    float s1, sg, v0;
    if (it->state == 11 || it->state == 13) return 0;
    s1 = strong ? 1.75f : 0.8f;
    sg = (it->x < enemy_x) ? -1.0f : 1.0f;
    it->spd = (sg * s1) * 1.0f;
    v0 = it->vy;
    it->vy = 1.0f * 1.75f;
    if (keep_fall) it->vy = (v0 < 0.0f) ? v0 : 0.0f;
    it->t688 = 30;
    if (side) it->vy = 0.8f;
    return 1;
}

/* ---- the P-switch's box (main+0x135df60 "box off", main+0x135e180 "box on"; vtable +0x620 = main+0x13d7210 is
   true while +0x16d0 < 2, which it is for a dropped P-switch; for a spring +0x620 is false, so nothing happens) [G] */
static inline void item_box_off(Item *it) {
    if (it->prof == 49 && it->box_mode == 0 && it->t_d29 == 0) { it->t_d29 = 4; it->box_mode = 1; }
}
static inline void item_box_on(Item *it) {
    if (it->prof == 49 && it->box_mode == 1 && it->t_d29 == 0) { it->t_d29 = 4; it->box_mode = 0; }
}

/* ---- state changes ---- */
static inline void item_exit_state(Item *it) {
    if (it->state == 0) {                  /* sub-state 1 exit 0x13731a0, state exit 0x1372bc0 */
        it->f524 &= ~0x200u; it->s0_sub = 0; it->s0_n = 0;
    } else if (it->state == 12) {          /* 0x1051c40 and the sub-state's 0x1052660 */
        it->s12_sub = 0; it->s12_n = 0;
        it->acc = 0.0f; it->grav = -0.1875f; it->f524 &= ~0x18u;
    } else if (it->state == 16) {          /* Carried exit 0x1055770 (WaitInAir's 0x1055820: nothing here) */
        if (it->s16_sub == 1) { it->carry = 0.0f; it->f524 &= ~0x100u; }
        it->s16_sub = 0; it->s16_n = 0; it->claw_free = 0;
        /* (acc8: no box on here. main+0x136e5e0 is the state-16 object's slot +0x28 = the state's ENTER (state 0's
           +0x28 is 0x1372790, its +0x40 the exit 0x1372bc0); the exit, +0x40 = main+0x136e6a0, is 0x10554c0 and the
           P-switch's vtable +0x5c0 = 0x13e91f0 -> +0x658 = 0x13d7240, an animation. The box on is item_ev_claw_take's.) */
    }
}
static inline void item_change_state(Item *it, int to) {
    int from = it->state;
    item_exit_state(it);
    it->state_prev = from; it->state_prev_n = it->state_n; it->state = to; it->state_n = 0;
    if (to == 0) {                         /* sub-state 1 enter 0x1372cb0 (+0x684 == -1, +0xd62 == 0 here) */
        it->s0_sub = 1; it->s0_n = 0;
        it->grav = -0.1875f; it->spd_tgt = 0.0f; it->vmax = -4.0f;
        if (from != 15) { it->spd = 0.0f; it->vy = 0.0f; }
        else it->gap |= ITEM_GAP_STATE;
    } else if (to == 16) {                 /* Carried enter 0x1055610 */
        it->s16_sub = 1; it->s16_n = 0; it->claw_free = 0;
        it->acc = 0.0f; it->spd = 0.0f; it->vy = 0.0f; it->f524 |= 0x100u;
    } else if (to != 12) it->gap |= ITEM_GAP_STATE;
}

/* ---- state 16 (main+0x10554b0; the same state functions as the Bob-omb's: bob.h bob_held_exec) [G] ----
   Carried 0x10556a0: once the claw has let go while the item touched nothing (claw_free), WaitInAir (enter 0x10557b0:
   step, speed, vy = 0, timer 10; the new sub-state does not run this update). WaitInAir 0x10557e0: the timer counts
   down; on its last count, or when +0x658 & 0xc or +0x528 bit 19, state 0. Returns 1 if the state changed. */
static inline int item_held_exec(Item *it) {
    if (it->s16_sub == 1) {
        if (it->claw_free) {
            it->carry = 0.0f; it->f524 &= ~0x100u;
            it->s16_sub = 2; it->s16_n = 0;
            it->acc = 0.0f; it->spd = 0.0f; it->vy = 0.0f; it->s16_timer = 10;
            return 2;
        }
        return 0;
    }
    if (it->s16_sub == 2) {
        uint8_t c = it->s16_timer;
        if (c != 0) it->s16_timer = (uint8_t)(c - 1);
        if (c != 0 && c != 1 && !(it->f658 & 0xcu) && !(it->f528 & 0x80000u)) return 0;
        item_change_state(it, 0);
        return 1;
    }
    it->gap |= ITEM_GAP_SUB;
    return 0;
}
/* the claw lets go (component 0x10beb20; claw.h CLAW_EV_LET_GO, in the claw's update before the item's): if the
   item touches nothing ((+0x658 & 0xc000c) == 0, +0x528 bit 19 clear) it stays in state 16 and Carried turns into
   WaitInAir on its update; otherwise its state changes at once (to 0 here; 1, 2, 6 or 0x11 under flags not seen).
   Only for an item still in state 16 (one thrown out of the hand by a carrier is in state 12 by then). */
static inline void item_ev_claw_release(Item *it) {
    if (it->state != 16) return;          /* (knocked out of the hand already: only the claw's side happens) */
    if (!(it->f658 & 0xc000cull) && !(it->f528 & 0x80000u)) it->claw_free = 1;
    else item_change_state(it, 0);
}
/* the take also turns the P-switch's box on (seen on every dumped take of a P-switch in cls3d: mode 1 -> 0, +0xd29 4
   -> 3 after the P-switch's own countdown). Read (acc8): the state-16 object's enter, slot +0x28 = main+0x136e5e0, with
   the version level (*(main+0x2a692f8)+0x28) >= 3 and the actor a P-switch calls main+0x135e180 (box on: only while
   +0xd29 == 0) and then the base enter 0x10553d0. So a P-switch taken while +0xd29 > 0 stays without its box while
   held (000c220001, 178 taken at 3,868). */
static inline void item_ev_claw_take(Item *it) { item_change_state(it, 16); item_box_on(it); }

/* ---- state 0, sub-state 1 (update 0x1372e70; after-collision 0x1372b80 only keeps a flag) [G] ---- */
static inline void item_s0_exec(Item *it) {
    if (it->prof == 48) { it->x = it->push_x + it->x; it->y = it->push_y + it->y; }   /* vtable +0x6b8 */
    if (it->f528 & 0x80000u) { it->spd = 0.0f; it->acc = 0.0f; it->gap |= ITEM_GAP_SUB; return; }
    if (!(it->f658 & 1u)) item_box_off(it);               /* in the air (+0x684 is -1 here) */
    else {
        it->spd = 0.0f; it->acc = 0.0f;
        if ((it->f658 & 0xcu) || it->on_spring) item_box_off(it); else item_box_on(it);
    }
    if (it->f658 & 0x4000u) {              /* pushing a wall: turn round, the kept speed is multiplied by 0 */
        it->dir ^= 1u; it->carry = -(it->carry * 0.0f);
    }
    it->f524 &= ~0x200u;                   /* (+0x684 is -1 here, so bit 9 is not set again) */
}

/* ---- state 12, SideBound (the item's copy 0x136fdb0 of 0x1052380; end test 0x1051c90) [G] ---- */
static inline int item_bound_exec(Item *it, float carry_y) {
    if (!(it->f658 & 1u)) item_box_off(it);
    if (it->f658 & 1) it->s12_flags |= 1u;
    if (it->s12_sub != 2) { it->gap |= ITEM_GAP_SUB; return 0; }
    if (!(it->s12_flags & 2u)) {
        uint32_t u = (fabsf(it->spd) >= 0.5f) ? 0u : (uint32_t)(it->f658 & 1);
        u |= (it->f528 >> 19) & 1u;
        if (u) { item_change_state(it, 0); return 1; }
    } else { it->gap |= ITEM_GAP_SUB; return 0; }
    if ((it->f658 & 0xdu) == 1u && it->vy <= 0.0f && !(it->f528 & 0x80000u)) {
        float f9 = it->spd * 0.8f;
        it->spd = (fabsf(f9) >= 0.0625f) ? f9 : 0.0f;
        if (!(it->f658 & 0x400u) && it->land_vy < 0.0f) {
            /* main+0x1052380 tests the collision object's carried y step +0x1078 (main+0x1079d00 copies it from +0x320
               when +0x107c bit 0; 0 in 70,332 of 70,346 dumped updates), not the ride (+0x258): a thrown item landing on
               a sinking top bounces (cls3d 0004300400 spring 229 on claw-held P-switch 178 at 2,391) */
            (void)carry_y;
            if (0.0f <= 0.0f) {
                float f6 = it->land_vy * -0.5f;
                if (3.4028235e38f < f6) f6 = 3.4028235e38f;
                it->vy = (fabsf(f6) >= 0.1875f) ? f6 : 0.0f;
            } else it->vy = 0.0f;
        }
    }
    if ((it->f658 & 0x4000u) && 0.0f < it->spd * it->vx) {
        float f9 = fabsf(it->spd);
        if (0.3f < f9) {
            float k = (it->s12_flags & 4u) ? 1.0f : 0.75f;
            it->dir ^= 1u;
            it->spd = f9 * k * bob_dirf(it->dir);
            it->spd_tgt = -it->spd_tgt;
        }
    }
    {
        float f6 = (it->s12_flags & 4u) ? 3.0f : 1.5f;
        if (it->s12_flags & 1u) { it->s12_flags &= ~4u; f6 = 0.3f; }
        it->spd_tgt = f6 * bob_dirf(it->dir);
    }
    {
        float f6 = fabsf(it->spd);
        if (it->s12_flags & 4u) {
            float dd = f6 - fabsf(it->spd_tgt);
            if (dd <= 1.1920929e-07f && -1.1920929e-07f <= dd) { it->s12_flags &= ~4u; it->spd_tgt = 1.5f * bob_dirf(it->dir); }
        }
        if (!(it->s12_flags & 4u)) it->acc = (f6 <= 2.0f) ? ((f6 <= 1.0f) ? 0.0f : 0.05f) : 0.07f;
        else it->acc = 0.5f;
    }
    return 0;
}

/* ---- the spring's own first part (main+0x13b8430 before the base update): its sideways push [G] ---- */
static inline void item_spring_push(Item *it) {
    float p = it->push_x, a = it->push_in_x;
    if (fabsf(a) <= fabsf(p)) p = a;
    else {
        /* main+0x13b8484..0x13b8494: fmin(a, 4), then -4 if a < -4 (Ghidra's pseudo-C shows only the lower clamp;
           acc5, 0020083000 spring 238 at 2,813: ask 4.877, the game moves 4) */
        float c = (a < -4.0f) ? -4.0f : (a < 4.0f ? a : 4.0f);
        if (c <= p) { if (!(p <= c)) { float n = p + -1.0f; p = (n <= p && c <= n && n != c) ? n : c; } }
        else { float n = p + 1.0f; p = (p <= n && n < c) ? n : c; }
    }
    it->push_x = p;
    {
        float q = it->push_y, b = it->push_in_y;
        if (fabsf(b) <= fabsf(q)) q = b;
        else if (q < b) { float n = q + 1.0f; q = (q <= n && n < b) ? n : b; }
        else if (b < q) { float n = q + -1.0f; q = (n <= q && b <= n && n != b) ? n : b; }
        it->push_y = q;
    }
    if ((it->push_x < 0.0f && (it->f658 & 0x1000u)) || (0.0f < it->push_x && (it->f658 & 0x2000u))) it->push_x = 0.0f;
    it->push_in_x = 0.0f; it->push_in_y = 0.0f;
}

/* ---- the spring's press (main+0x13b8430: the rider search main+0x13b9a50, then the machine at +0x17d8 whose
   pressed state runs main+0x13b7c20, then the base update, then the riders' throw) [G] ----
   found: riders the search added to the list in this update (the caller decides who: things whose feet touch the
   spring's top: an item (type 0, 2, 4) with vy <= 0; an enemy (type 3, 5) unless it rises (vy > 0), is flagged
   (+0x521 bit 2, +0x524 & 0x10400010) or ...; each added one gets the hold, vtable +0x1c0, unless already held). */
static inline void item_spring_press(Item *it, int found) {
    if (it->sp_n + found > 20) found = 20 - it->sp_n;
    it->sp_n += found;
    if (it->sp_m == 1) { if (it->sp_n != 0) it->sp_m = 2; return; }   /* (seen: idle -> pressed when the list is not empty) */
    if (it->sp_m != 2) { it->gap |= ITEM_GAP_SUB; return; }
    if (it->sp_phase == 0) {
        float p = it->press + 1.0f; it->press = p;
        if (p < 4.0f) return;
        it->press = 4.0f; it->sp_phase = 1; it->sp_wait = 5;
    } else if (it->sp_phase == 1) {
        if (it->sp_wait != 0) { it->sp_wait--; if (it->sp_wait != 0) return; }
        it->sp_phase = 2; it->sp_launch = 1;
    } else if (it->sp_phase == 2) {
        float p = it->press + -1.0f; it->press = p;
        if (0.0f < p) return;
        it->sp_phase = 0; it->sp_launch = 0; it->press = 0.0f; it->sp_m = 1;   /* (+0x16a0 = 0 too) */
    }
}
/* after the base update: with the launch flag the riders are thrown (an item rider: vy = 5.5, or 2.75 with a
   ceiling less than 15 px over the spring (main+0x13b9dc0), then its vtable +0x1c8 if it is above the spring's y,
   else +0x1d8) and the list is emptied. Returns 1 when the riders are thrown. (Without the flag the riders are let
   go and the list emptied only when the spring's own condition says so: its +0x6e8 object missing or in mode 2,
   +0x530 bit 0 clear, +0x521 bit 2 set or +0x31c != 0; not seen, not modelled.) */
static inline int item_spring_throw(Item *it) {
    if (it->sp_n == 0 || !it->sp_launch) return 0;
    it->sp_nlast = it->sp_n; it->sp_n = 0;
    return 1;
}

/* ---- the move (main+0x1290e30; bob.h's bob_integrate, the same code) ---- */
/* (acc17) ITEM_HELD_CARRY: as bob.h's BOB_HELD_CARRY [G, read: main+0x1290e30, decomp303/01290e30.c l. 92-264]: in state 16
   the move still adds the ground's step and the kept sideways speed +0x320 (unless +0x524 & 0x1400390: really held);
   only the speed part is skipped. Seen and dumped: 19b9c0b000 P-switch 148 at 3,253 (runs/acc17d6_trace): let go by its
   claw and still in state 16, it leaves P-switch 166's top at 3,252 with +0x320 = -0.45 and moves by it at 3,253. */
#ifndef ITEM_HELD_CARRY
#define ITEM_HELD_CARRY 1
#endif
static inline void item_integrate(Item *it, float carry_x, float carry_y) {
    if ((it->f524 & 0x10080000u) == 0x80000u) {           /* held by a spring that is being pressed */
        if (it->f658 & 1) {
            float v = it->vy; if (0.0f < v) v = 0.0f;
            v = v + -0.1875f; if (!(it->vmax <= v)) v = it->vmax;
            it->x = carry_x + it->x; it->y = carry_y + it->y;
            it->vy = v; it->y = it->y + v;
            return;
        }
        it->f524 &= ~0x80000u;
    }
    {
        float px = carry_x, py = carry_y, dx;
        if (it->f524 & 0x400010u) { px = 0.0f; py = 0.0f; } else if (it->f524 & 0x280u) px = 0.0f;
        if (1.1920929e-07f < px || px < -1.1920929e-07f) {
            float s = px + it->vx;
            if (s <= 1.1920929e-07f && -1.1920929e-07f <= s) px = px - ((it->dir == 3 || it->dir == 1) ? -0.1f : 0.1f);
        }
        dx = px + 0.0f;
        if (it->carry != 0.0f) {
            if (!(it->f524 & 0x1400390u)) dx = dx + it->carry; else { it->carry = 0.0f; it->carry_n = 0; }
        }
        py = py + 0.0f + 0.0f; dx = dx + 0.0f;
        it->y = py + it->y;
        it->x = dx + it->x;
    }
    if (ITEM_HELD_CARRY && it->state == 16) return;        /* (acc17) main+0x1290e30: the `state != 0x10` test comes after x, y += the steps */
    {
        float a = fabsf(it->acc), cur = it->spd, tgt = it->spd_tgt;
        if (tgt > cur) { float n = cur + a; cur = (tgt <= n || n < cur) ? tgt : n; it->spd = cur; }
        else if (tgt < cur) { float n = cur - a; cur = (n <= tgt || cur < n) ? tgt : n; it->spd = cur; }
        it->vx = cur;
    }
    if (it->f528 & 0x4000u) {
        float lim = it->vmax * -0.25f; if (!(lim >= 0.0f)) lim = it->vmax * 0.25f;
        if (!(lim < it->vy)) it->f528 &= ~0x4000u;
    }
    { float v = it->grav + it->vy; it->vy = (it->vmax <= v) ? v : it->vmax; }
    if (!(it->f524 & 0x1000u) && ((it->f658 & 8u) || (it->f524 & 0x100000u))) {
        float v = it->vy; if (0.0f < v) v = 0.0f;
        v = v + -0.1875f; if (!(it->vmax <= v)) v = it->vmax;
        it->vy = v;
    }
    it->y = it->vy + it->y;
    it->x = it->vx + it->x;
}

/* first half of one update: carry_x, carry_y = the step of what it stood on (solid_top_dx/dy), 0 on tiles */
#ifndef ITEM_RIDE_FIRST
#define ITEM_RIDE_FIRST 1
#endif
#ifndef ITEM_SPRING_HALF_RIDE
#define ITEM_SPRING_HALF_RIDE 1
#endif
static inline void item_step_pre(Item *it, float carry_x, float carry_y) {
    int changed = 0;
#if ITEM_SPRING_HALF_RIDE
    /* the spring's preExecute, vtable +0x40 = main+0x13b83f0 [read 2026-11-16, acc5; the P-switch's and carrier's
       main+0x135a8f0 and the coin's and Bob-omb's main+0x128a2d0 have no such step]: before the enemy base's
       preExecute, a rising ride (+0x258 > 0) is halved while +0x658 bit 2 is set (the hold of a spring's rider search,
       +0x658 |= 7, which an earlier spring's update in the same frame may have just set): +0x258 = s + |s| * -0.5;
       then +0xd2a = 0 (not kept). Seen: +0x678 = half the top's step for every spring standing on a rising spring */
    if (it->prof == 48 && carry_y > 0.0f && (it->f658 & 4u)) { float a = carry_y < 0.0f ? -carry_y : carry_y; carry_y = carry_y + a * -0.5f; }
#endif
    it->r258 = carry_y;                                   /* +0x258 (main+0x1079e20's head test) */
#if ITEM_RIDE_FIRST
    /* the ride first: the preExecute (vtable +0x40 -> main+0x8d7c70: x = +0x254 + x, y = +0x258 + y) runs before the
       update (+0x48), whose state 0 adds the spring's push (vtable +0x6b8) [read 2026-11-15, solid worker and mach3;
       cls3d 0042108000 spring 238 at 3,269] */
    it->x = carry_x + it->x; it->y = carry_y + it->y;
#endif
    if (it->prof == 48) item_spring_push(it);
    if (it->t_d29) it->t_d29--;                            /* (0x13b8430 / 0x13e9040, before the base update) */
    it->plat_dx = carry_x;
    if (it->t53c) it->t53c--;
    if (it->tc3c) it->tc3c--;
    if (it->t688) it->t688--;
    if (it->tc38) it->tc38--;
    if (it->t2e4) it->t2e4--;
    /* (acc10) the frame calc main+0x8d7c70: +0x2bc 8 (a bump attack, chamber.h ch_brk_touch) -> 7 and vtable +0x140 =
       main+0x135a960 for springs and P-switches (read): unless +0x524 bit 15, +0x524 bits 19, 20 and +0x658 bits 0..3,
       6..8 cleared and vy = 3; with it, +0x658 bit 24 cleared. Any other value above 0 just loses one */
    if (it->t2bc == 8) { it->t2bc = 7;
        if (!(it->f524 & 0x8000u)) { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; it->vy = 3.0f; }
        else it->f658 &= 0xfffffffffeffffffull; }
    else if (it->t2bc) it->t2bc--;
    switch (it->state) {
    case 0: item_s0_exec(it); it->s0_n++; break;
    case 12: changed = item_bound_exec(it, carry_y); if (!changed) it->s12_n++; break;
    case 16: changed = item_held_exec(it); if (changed != 1) it->s16_n++; if (changed == 2) changed = 0; break;
    default: it->gap |= ITEM_GAP_STATE; break;
    }
    if (!changed) it->state_n++;
    /* the ride: moved by its ground's step before its own move, in every state, also while held (solid.md "Riding";
       bob.h does the same; the move's own carried step, collision object +0x1074, is 0 here) */
#if !ITEM_RIDE_FIRST
    it->x = carry_x + it->x; it->y = carry_y + it->y;
#endif
    /* the "pressed on a spring" path comes first in main+0x1290e30 and runs in every state, also while held */
    if (ITEM_HELD_CARRY || it->state != 16 || ((it->f524 & 0x10080000u) == 0x80000u && (it->f658 & 1))) item_integrate(it, 0.0f, 0.0f);
    else if (it->carry != 0.0f && (it->f524 & 0x1400390u)) { it->carry = 0.0f; it->carry_n = 0; }
}

/* Whether a query links the mover into its feet shape's rider list [G, read 2026-11-15 (mach2): main+0xe20230, the
   owner-callback test after the last casts of main+0xe19390 (solid.md "Which contacts reach an owner's callback",
   condition 5)]: for the feet, core+0x326 bit 1 (set by main+0x1079e20 only while actor +0x608 > 0: never here), or the
   body moved in y since its last query by more than 1e-5 (main+0x2319xxx kFlat; core+0x2a0 -> the place the query
   ends at, core+0x2a8 -> the place the last one ended at), or this query's own vertical push (core+0x2b4 = that place
   minus the actor's y before the query, written by main+0xe19390 after the casts) is beyond 1e-5. The shape's update
   (main+0xe2c2f0 -> 0xe2c870) rides only the movers in its lists and then clears them, so the ride at frame t needs
   the link at the query of t - 1. Seen (dumps runs/mach2a_trace, +0x674 = the ride): cls610 2000081941 spring 229
   let go by claw 228 on carrier 260's top at 4,493 (in WaitInAir: no move, no push): ride -1.5 at 4,493, 0 from
   4,494. An item or Bob-omb standing in state 0 always has the push (gravity's step undone by the floor). */
/* (acc12) A stuck query joins no shape's rider list: main+0xe19390's step 9 (the joins, main+0xe20230 and the relink) runs
   only while core+0x2bd bit 0 (+0x2bc bit 8, the stuck bit just set) is clear (the
   rider-handle words +0x330.. are not written either). So a stuck mover is not in its feet shape's list: no ride at the
   next frame, and a spring's search does not find it (0b14006224 Bob-omb 224 at 3,250 on rising spring 238). */
#ifndef ITEM_STUCK_NOLINK
#define ITEM_STUCK_NOLINK 1
#endif
static inline int item_feet_link(float y_end, float y_last, float y_before) {
    float moved = y_end - y_last, push = y_end - y_before;
    return !(moved <= 1e-05f && moved >= -1e-05f) || !(push <= 1e-05f && push >= -1e-05f);
}

/* main+0x12941e0 after the contact flags: the kept sideways speed +0x320 (bob_carry_after) */
static inline void item_carry_after(Item *it) {
    float v0 = it->carry;
    it->carry_out = 0.0f;
    if (1.1920929e-07f < v0 || v0 < -1.1920929e-07f) {
        float v = (v0 < -4.0f) ? -4.0f : (v0 < 4.0f ? v0 : 4.0f); int now = 0;   /* clamped to [-4, 4] (main+0x1294444: fmin with 4, then -4 if below; as bob_carry_after, acc5) */
        if (fabsf(v) <= 1.0f) {
            int n = it->carry_n;
            if (n != 0) { it->carry_n = n - 1; if (n < 2) now = 1; else v = it->carry; } else now = 1;
        } else {
            float lim = (v <= 0.0f) ? -1.0f : 1.0f, n2;
            if (lim <= v) { if (lim < v) { n2 = v - 0.1f; v = (n2 <= v && lim <= n2 && n2 != lim) ? n2 : lim; } }
            else { n2 = 0.1f + v; v = (v <= n2 && n2 < lim) ? n2 : lim; }
            { int n = it->carry_n; if (n != 0) { it->carry_n = n - 1; if (n < 2) now = 1; else v = it->carry; } else now = 1; }
        }
        if (now) it->carry = v;
        it->carry_out = v;
        {
            int wall = (0.0f < v) ? ((it->f658 & 0x2000u) != 0) : ((it->f658 & 0x1000u) != 0);
            if (wall && now) { it->carry = 0.0f; it->carry_n = 0; }
            else if (((it->f658 & 1) || (it->f524 & 0x1400390u)) && now && !wall) { it->carry = 0.0f; it->carry_n = 0; }
        }
    }
}

/* the collision query (solid.h) and main+0x1079e20. px, py: the place before this update's moves (+0x304/+0x308).
   top[], box[], side[]: the other actors' shapes as their owners left them this frame (not the item's own).
   B, t, rider: the note blocks, the frame, this item's rider bit (B may be 0). */
/* main+0x1079e20 (read 2026-11-15, mach4: l. 136-240 of its decompile): the head flags (+0x658 0x1000000, 0x2000000,
   0x8000000, 0x40000000) and vy = 0 are skipped for an actor whose +0x6e8 resolver has +0x120 bit 0 (springs and
   P-switches: 0x201 in the heap dump runs/heap1_trace at 2,400 for 229, 238, 251, 258, 260; Bob-ombs have no resolver)
   when vy + +0x258 (the ride's y step) > 6 (or +0xcfe bit 5: 0 in every dump) and the chosen head record's owner is an
   actor whose own chosen feet record is on a shape of this actor (core+0x198 = the owner of this actor's shapes).
   Not modelled: core+0x3c1 bit 0 (a sensor flag word; taken as clear). 0070128430 P-switch 180 at 2,720 (rider 160
   pressed against the ceiling stands on it: the game keeps vy 5.3125) */
#ifndef ITEM_HEAD_RIDER_KEEP
#define ITEM_HEAD_RIDER_KEEP 1
#endif
/* (acc17) ITEM_LAUNCH_KEEP [G, read: main+0x1079e20 (decomp303/01079e20.c l. 137-141): the exception is taken when
   vy + +0x258 > 6 OR +0xcfe bit 5; main+0x128c950, the spring's launch of a rider, sets +0xcfc |= 0x200000 (that bit),
   and the update's end main+0x128b250 clears it (mask 0x2e47f7b9)]: the bit was taken as never set ("0 in every dump":
   it is gone by the update's end). So an item a spring launches under something that stands on it keeps the launch
   speed through that update's head hit even when vy + the ride step is 6 or less. Dumped: 2f4db80060@92 P-switch 178 at
   4,849 (runs/acc17d20_trace: vy 5.3125, ride step -0.1875, head record on P-switch 160's box, 160's feet record on
   178: +0x658 0, vy kept; at 4,850 the flags and vy 0). */
#ifndef ITEM_LAUNCH_KEEP
#define ITEM_LAUNCH_KEEP 1
#endif
static inline int item_head_rider_keep(const Item *it, const SolidHit *h) {
    if (!ITEM_HEAD_RIDER_KEEP || it->prof == 75) return 0;
    if (!(it->vy + it->r258 > 6.0f) && !(ITEM_LAUNCH_KEEP && it->cfc21)) return 0;
    if (h->hit_owner[2] <= 0) return 0;
    for (int k = 0; k < it->onme_n && k < 4; k++) if (it->onme[k] == h->hit_owner[2]) return 1;
    return 0;
}
/* (acc14) THE CONTACT OWNER THROUGH A STUCK QUERY [G]: main+0xe19390's last step (the rider-list joins and the handle
   words core+0x330.., which the item's collision object exposes at +0x358: the owner of its chosen feet record) is skipped
   while the stuck bit is set (solid.md "acc12"), so a stuck item keeps the contact owner of its last query that was not
   stuck; main+0xe207b0 reads it (a mover ignores the shapes of an owner that lists it: SolidTop / SolidBox.owner_on).
   Dumped: 3acab00015 at 3,909 / 3,910, P-switch 148 stuck since 3,907 keeps 174 (+0x358 = handle of 174) though both
   are at y 1,558, so 174's right sensor inside 148's box records nothing (the model pushed 174 out by 8). */
#ifndef ITEM_STUCK_OWNER
#define ITEM_STUCK_OWNER 1
#endif
/* (acc16) a pushed-through feet record writes no handle [G]: main+0xe19390's step 9 writes core+0x330 + 8 * side from
   main+0xe20230's shape only, which refuses a record whose +1 (on the face) or +3 is clear (a pushed-through record has +1 = 0, main+0xe32260 / 0xe31e40). Dumped:
   377c180000@104 P-switch 160 at 2,641 pushed through out of 152's box (y 1,359.81 -> 1,367.81): its +0x358 handle is
   none (runs/acc16d5_trace), so 152's head records 160's box at 2,642 (1,357.8125) */
/* (acc16) the one-way ceiling's margin needs last update's head record to have been that one-way shape (or none)
   [G: main+0xe2b3c0 case 2, solid.h SolidSensors.ow_margin]; +0x658 bit 25 is set for an actor's box as well (solid.h
   SOLID_CEIL_OW for hb >= 0), so a head record on a box must not allow it: Item.hown > 0 (a box's owner) refuses it.
   Seen: 3445d80448@100 spring 238 at 3,574 (head on P-switch 176's box at 3,573; the model then met the ceiling 1,568
   through the margin from above it and went to 1,555.5; the game 1,560). Not done for the Bob-omb (no head owner kept). */
#ifndef ITEM_OWM_SHAPE
#define ITEM_OWM_SHAPE 1
#endif
#ifndef ITEM_HDEC_FIRST
#define ITEM_HDEC_FIRST 1
#endif
#ifndef ITEM_PT_NOOWNER
#define ITEM_PT_NOOWNER 1
#endif
static inline int32_t item_contact_owner(const Item *it) {
    if (ITEM_HDEC_FIRST && it->hdec) return 0;   /* (acc16) main+0xe207b0 tests the owner core's +0x2ba bit 7 (core+0x2b8 bit 23) before
       its contact owners, also for a stuck query: 11fe290080@100 P-switch 181 stuck at 3,016 with bit 23 (core +0x2b8
       0x3f81600b, feet handle still 168 at core+0x348, dump acc16d7: item core at actor +0x28f0) - 168's left sensor at
       3,017 is pushed through 181's box (+8) */
    if (ITEM_STUCK_OWNER && ((it->f658 >> 38) & 1u)) return it->cown;
    return it->on_id >= 0 && !it->hdec && !(ITEM_PT_NOOWNER && it->on_pt) ? it->on_id : 0;
}
static inline void item_collide(Item *it, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                                const SolidBox *box, int nbox, const SolidSide *side, int nside,
                                BobBlocks *B, int t, uint32_t rider) {
    SolidSensors sn; SolidHit h; int gl = -1;
    item_sensors(it, &sn);
    sn.has_g = 1; sn.gx = it->gx; sn.gy = it->gy;
    sn.ow_margin = !(it->f658 & 0x1000000u) || ((it->f658 & 0x2000000u) && (!ITEM_OWM_SHAPE || it->hown <= 0));   /* (acc16) ITEM_OWM_SHAPE */
    if (!it->on_box) { for (int i = ntop - 1; i >= 0; i--) if (top[i].id == it->on_id) { gl = i; break; } }   /* (the last: speed only) */
    else for (int i = nbox - 1; i >= 0; i--) if (box[i].id == it->on_id) { gl = 1000 + i; break; }
    int stl = (int)((it->f658 >> 38) & 1u);   /* the last query's stuck bit (core+0x2c5 bit 0): start from (px, py) (solid4) */
    int32_t cown0 = item_contact_owner(it);   /* (acc14) kept if this query is stuck (ITEM_STUCK_OWNER) */
    it->f660 = it->f658; it->f658 = 0;
    float ey = it->y;                      /* the feet's place before the query (bob.h's bob_block_touch_at needs it) */
    /* the carriers' side shapes have +0x268 = 0x500000; main+0xe20970 refuses a shape with +0x268 bit 22 to a sensor whose
       mask word core+0x398 + 0xc dir has (& 0x600000) == 0x200000, which an item's sensors have in every state but a
       P-switch's 14 (set by main+0x1078ab0; read 2026-11-16; seen: no item has a side record on a carrier side in the
       six trials). So an item is never stopped by a carrier's side (settles 1001000041 item 229 at 4,503) */
    if (!(it->prof == 49 && it->state == 14)) nside = 0;
    solid_query(T, top, ntop, box, nbox, side, nside, it->side_last, gl, it->feet_last, &sn, px, py, stl ? px : it->x, stl ? py : it->y, &h);
    if (h.stuck) it->f658 |= 1ull << 38;
#ifdef ITEM_TRACE_HIT
    ITEM_TRACE_HIT(it, &h, px, py);                       /* (a checker's hook) */
#endif
    it->feet_link = (ITEM_STUCK_NOLINK && h.stuck) ? 0 : item_feet_link(h.y, it->qy, stl ? py : it->y); it->qy = h.y; it->hdec = h.hdec; it->hown = h.hit_owner[2];   /* (solid4: the place the query started from) */
#ifdef SOLID_HAS_FTOP
    it->ftop_lo = (uint32_t)h.ftop; it->ftop_hi = (uint32_t)(h.ftop >> 32);
#endif

    it->x = h.x; it->y = h.y; it->gstat1 = h.gstat1;
    uint32_t tdone = 0;
    if ((h.flags & SOLID_GROUND) && !(h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) && B) {
        for (int tx = h.ground_tl; tx <= h.ground_tr; tx++) if (solid_tile(T, tx, h.ground_row) == SOLID_T_NOTE) {
            int k = bob_block_touch_at(B, t, tx, rider, &it->gap, ey);
            if (tx >= 0 && tx < 32) tdone |= 1u << tx;
            if (k == 1 || k == 2) item_note_hold(it);
            if (k >= 2) item_note_launch(it);
        }
    }
    {   int k = bob_note_box_touch_m(B, t, &h, box, rider, &it->gap, tdone);   /* (acc14) a note block's own box chosen */
        if (k == 1 || k == 2) item_note_hold(it);
        if (k >= 2) item_note_launch(it); }
    it->on_id = -1; it->feet_last = (h.flags & SOLID_GROUND) ? 1 : 0;
    it->side_last[0] = h.side_id[0] >= 0 ? h.side_id[0] : ((h.flags & SOLID_WALL_R) ? (SOLID_SIDE_TIE && h.hit_owner[0] > 0 ? -1000 - h.hit_owner[0] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    it->side_last[1] = h.side_id[1] >= 0 ? h.side_id[1] : ((h.flags & SOLID_WALL_L) ? (SOLID_SIDE_TIE && h.hit_owner[1] > 0 ? -1000 - h.hit_owner[1] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    if ((h.flags & SOLID_GROUND) && it->vy <= 0.0f) {
        it->f658 |= 1u;
        if (h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) { it->f658 |= 0x102u; it->f658 &= ~8ull; }
        else it->f658 &= ~0xaull;
        if (SOLID_GNOTE && h.gnote) it->f658 |= 8u;   /* (acc17) the ground's kind is 0x1b */
        it->land_vy = it->vy; it->vy = 0.0f;
    }
    it->on_spring = 0;
    if (h.flags & SOLID_ON_TOP) { it->on_id = top[h.ground_top].id; it->on_spring = top[h.ground_top].kind == 0x24; }
    if (h.flags & SOLID_ON_BOX) it->on_id = box[h.ground_box].id;
    it->gx = h.gx; it->gy = h.gy; it->on_box = (h.flags & SOLID_ON_BOX) ? 1 : 0; it->on_pt = h.gpt;
    if ((h.flags & SOLID_CEIL) && !item_head_rider_keep(it, &h)) {   /* bit 25 more for a one-way tile (rows 98, 99), not for a solid one (row 125) */
        it->f658 |= 0x1000000u | ((h.flags & SOLID_CEIL_OW) ? 0x2000000u : 0u); it->ceil_vy = it->vy; if (it->vy > 0.0f) it->vy = 0.0f;
    }
    if (h.flags & SOLID_WALL_L) { it->f658 |= 0x1000u; if (it->vx < 0.0f) it->f658 |= 0x4000u; }
    if (h.flags & SOLID_WALL_R) { it->f658 |= 0x2000u; if (it->vx > 0.0f) it->f658 |= 0x4000u; }
    /* main+0x1079e20 also sets bit 14 when the wall is on the side the actor faces (vtable +0x158 = +0x26c), whatever
       its vx (read; seen: a P-switch at rest facing left against the left wall, an item pushed by a carrier) */
    if ((it->dir == 0 && (h.flags & SOLID_WALL_R)) || (it->dir == 1 && (h.flags & SOLID_WALL_L))) it->f658 |= 0x4000u;
    if (it->f524 & 0x80000u) it->f658 |= 7u;
    if ((it->f524 & 0x101000u) == 0x100000u) it->f658 |= 0xbu;
    if (!(it->f658 & 2u) && (it->f660 & 2u) && !(it->f524 & 0x1400390u)) it->carry = it->plat_dx;
    item_carry_after(it);
    if (h.stuck) it->cown = cown0;   /* (acc14) ITEM_STUCK_OWNER */
}

/* A head bump passed down a stack [G] (read: main+0x12941e0 after the query -> main+0xd81e60): when an actor's head
   hits (core+0x2b8 & 0x402000) while its chosen feet record is another actor's top of kind 0x00 / 0x10 / 0x20 / 0x24
   (attribute & 0x700000 = 0x200000 tops pass only for owners of profile 48..53: springs and P-switches), the owner
   below gets vy = 0 if vy > 0 (an enemy only unless +0x524 & 0x4000010), provided the owner's head (y + head c) is below
   the bumper's; then the same from the owner down (stopped when the owner did not move up and its +0x258 < 0).
   The caller applies it to the owner after the bumper's update: `item_bumps_below(it)` says whether it applies (the
   owner must be a spring or P-switch, on_id; not a box), `item_stack_bump(below, bumper's head y)` does one step.
   (Not modelled: the recursion further down, the owner's +0x258 test, the bumper's vtable +0x348 for non-items.) */
static inline float item_head_off(const Item *it) { return it->prof == 48 ? 12.5f : 10.0f; }
static inline int item_bumps_below(const Item *it) { return (it->f658 & 0x1000000u) && it->on_id >= 0; }   /* top or box */
static inline int item_stack_bump(Item *below, float above_head_y) {
    if (!(below->y + item_head_off(below) < above_head_y)) return 0;
    if (below->vy > 0.0f) below->vy = 0.0f;
    return 1;
}

/* one item's update with solid.h; the ride step is that of the SolidTop / SolidBox whose id is it->on_id.
   px, py: its place at the end of its last update (+0x304/+0x308); a claw may have moved it since (claw.h's put,
   earlier in the frame), so they are given apart from it->x, it->y. item_step() = item_step_at(it->x, it->y). */
static inline void item_step_at(Item *it, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                                const SolidBox *box, int nbox, const SolidSide *side, int nside,
                                BobBlocks *B, int t, uint32_t rider) {
    float cx = 0.0f, cy = 0.0f;
    if (!it->feet_link) ;                                  /* not in its shape's rider list: no ride (item_feet_link) */
    else if (!it->on_box) { for (int i = 0; i < ntop; i++) if (top[i].id == it->on_id) solid_top_ride(&top[i], it->gx, it->gy, &cx, &cy); }
    else if (!it->on_pt) for (int i = 0; i < nbox; i++) if (box[i].id == it->on_id) solid_box_ride(&box[i], it->gx, it->gy, &cx, &cy);   /* main+0xe30960 on the top face (-8, 16) -> (8, 16) */
    item_step_pre(it, cx, cy);
    item_collide(it, px, py, T, top, ntop, box, nbox, side, nside, B, t, rider);
}
static inline void item_step(Item *it, const SolidTiles *T, const SolidTop *top, int ntop,
                             const SolidBox *box, int nbox, const SolidSide *side, int nside,
                             BobBlocks *B, int t, uint32_t rider) {
    item_step_at(it, it->x, it->y, T, top, ntop, box, nbox, side, nside, B, t, rider);
}

/* ================= the loose coin, profile 75 (item.md "The loose coin") =================
   An enemy-base actor (vtable main+0x2930180; the hit component is the enemy's, main+0x1360380 -> 0x12079a0) made by an
   explosion before the switch from each coin tile it takes. The physics is the enemy base's (item_integrate, the
   SideBound of state 12 = item_bound_exec); its own parts: the state-0 sub-state update main+0x1369b70 ->
   main+0x13a23b0 (bounces, the speed kept in +0x11e0, one draw of the gameplay random generator on its first landing),
   the life +0x1218 (main+0x135f740), the throw main+0x135fdc0, and its sensors (feet at y + 1). The coin's state is
   kept in an Item (prof 75; spd +0x274, keep below +0x11e0) plus ItemCoin. */
typedef struct ItemCoin {
    int32_t  cnt;                  /* the state-0 sub-state object's +0x69: ground updates seen (bounce 1: vy 2, 2: vy 1, >2: slide) */
    float    keep;                 /* +0x11e0: the speed it slides at once the bounces are over (+-0.34 after a carrier's throw) */
    int32_t  life;                 /* +0x1218: 300 at the start; the delete request when it runs out (main+0x135f740) */
} ItemCoin;
/* the gameplay random generator (sead::Random, xorshift128; main+0x29a150 = getU32): *(*(actor+0x48)+0x140)+0x100)+8 */
static inline uint32_t item_rng_next(uint32_t *s) {
    uint32_t t = s[0] ^ (s[0] << 11);
    s[0] = s[1]; s[1] = s[2]; s[2] = s[3];
    s[3] = s[3] ^ (s[3] >> 19) ^ t ^ (t >> 8);
    return s[3];
}
/* a coin as its creation leaves it (seen in 11 coins: the first dumped record, before its first update): the tile
   (tx, ty); dir +0x26c (the chamber draws it, chamber.h ch_coin_spawn); create main+0x135f170 + the enemy base's
   main+0x1286ee0; vy 0.8, gravity -0.14, fall limit -8, target speed 4, step 0 (the coin's parameters, seen) */
static inline void item_coin_init(Item *it, ItemCoin *c, int tx, int ty, uint32_t dir, uint32_t serial) {
    for (unsigned i = 0; i < sizeof *it; i++) ((unsigned char *)it)[i] = 0;
    it->prof = 75; it->serial = serial;
    it->x = (float)(tx * 16 + 8); it->y = (float)(ty * 16); it->qy = it->y;
    it->vy = 0.8f; it->dir = dir; it->spd_tgt = 4.0f; it->vmax = -8.0f; it->grav = -0.14f;
    it->state = 0; it->state_prev = -1; it->f520 = 0x80000018u; it->f524 = 4u;
    it->on_id = -1; it->side_last[0] = it->side_last[1] = -1;
    c->cnt = 0; c->keep = 0.0f; c->life = 300;
}
/* state 0, the coin's sub-state update main+0x1369b70 -> main+0x13a23b0(actor, 0, 1, &cnt) [G, read]. Uses the contact
   flags of its last update. rng: the gameplay generator (one draw on the first ground update) */
static inline void item_coin_s0_exec(Item *it, ItemCoin *c, uint32_t *rng) {
    float keep0 = c->keep;
    uint32_t f = (uint32_t)it->f658;
    if (f & 1u) {
        if (c->cnt > 2) it->spd = keep0;
        else {
            c->cnt++;
            if (!(f & 0x40cu)) it->vy = c->cnt == 1 ? 2.0f : c->cnt == 2 ? 1.0f : 0.0f;   /* table main+0x2320700 */
            it->spd = it->spd * 0.5f;
        }
    }
    if (f & 0x1000000u) it->vy = -2.0f;                 /* a ceiling */
    if (f & 0x4000u) { it->spd = -it->spd; c->keep = -keep0; }   /* a wall in its way */
    if (it->f528 & 0x80000u) { it->spd = 0.0f; c->keep = 0.0f; c->cnt = 3; }   /* +0x52a bit 3 */
    if ((f & 1u) && c->cnt == 1) {                      /* main+0x1369bd0: the first landing draws its sideways speed */
        union { uint32_t u; float f; } b; float s;
        b.u = (item_rng_next(rng) >> 9) | 0x3f800000u;
        s = (b.f + -1.0f) * 0.31f + 0.35f;              /* main+0x2319354, 0x2318838 */
        it->spd = it->dir == 1 ? -s : s;                /* vtable +0x158 = main+0x8d8ab0 (+0x26c) */
    }
}
/* state 0 (the handler's Fall) entered again, from SideBound [G, read 2026-11-15 (mach2): Fall's enter main+0x13698e0
   and its speed slot main+0x136a020 (handler vtable main+0x2932a30 +0x188)]:
   - main+0x136a020: +0x284 = 0, +0x11e0 = 0; (the state before, +0x408, not 15:) +0x274 = 0, vy = 0 when the spawn kind
     +0x11e4 is 10 or the state before was 16 or 12, else 0.8 for spawn kind 9 or 3 (a blast's coin: its creation), else
     2.0; then target +0x278 = 4, fall limit +0x27c = -8, gravity +0x280 = -0.14;
   - the count +0x69 = 3 when the state before was 12 (0 from 15, not here); the coin's box words +0x12a0.. (drawing and
     the hit box: not kept);
   - **one draw of the gameplay generator: +0x26c = w >> 31** (also after a carrier's throw: only state 15 with +0xb40 <=
     1 skips it); +0x528 bit 20 cleared.
   (The same enter runs at the coin's creation: item_coin_init's values, and the 4th draw chamber.h makes.) */
static inline void item_coin_enter0(Item *it, ItemCoin *c, uint32_t *rng) {
    it->acc = 0.0f; c->keep = 0.0f; it->spd = 0.0f;
    it->vy = (it->state_prev == 16 || it->state_prev == 12) ? 0.0f : 0.8f;
    it->spd_tgt = 4.0f; it->vmax = -8.0f; it->grav = -0.14f;
    if (it->state_prev == 12) c->cnt = 3;
    it->dir = item_rng_next(rng) >> 31;
    it->f528 &= ~0x100000u;
}
/* thrown by a carrier's side: vtable +0x1e0 = main+0x135fdc0 (+0x11e0 = -0.34 to the left, 0.34 to the right; then
   the enemy's throw to SideBound, which chamber.h's ch_item_side_throw does) */
static inline void item_coin_throw_keep(ItemCoin *c, uint32_t dir) { c->keep = dir == 1 ? -0.34f : 0.34f; }   /* main+0x2318b5c / 0x2318750 */
/* the enemy's throw to SideBound (main+0x128c9f0 -> state 12 by 0x1051700, SideBound's enter 0x10817e0 -> 0x1052180),
   as bob.h's bob_ev_side_throw; dir = 1: thrown to the left. chamber.h's ch_item_side_throw is this. */
static inline void item_side_throw(Item *it, uint32_t dir) {
    float d = dir == 1 ? -1.0f : 1.0f;
    it->t2e4 = 2; it->f520 &= ~0x10000000u; it->f658 |= (dir == 1) ? 0x40000u : 0x80000u; it->tc38 = 4;
    it->carry = 0.0f; it->carry_n = 0;
    item_change_state(it, 12);
    it->s12_flags = 0; it->s12_sub = 2; it->s12_n = 0; it->dir = dir;
    it->spd_tgt = 1.5f * d; it->spd = d * 3.0f;
    if (it->tc3c != 0) { it->spd = d * 0.1f; it->spd_tgt = d * 3.0f; it->s12_flags |= 4u; }
    it->tc3c = 5;
    if (it->vy < 2.4f) { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; it->vy = 2.4f; }
    it->f524 |= 8u; it->s12_t = 15.0f;
}
/* first half of a coin's update (main+0x135f740 -> the enemy base main+0x128acc0, as item_step_pre) */
static inline void item_coin_step_pre(Item *it, ItemCoin *c, uint32_t *rng, float carry_x, float carry_y) {
    int changed = 0;
    it->plat_dx = carry_x;
    if (it->t53c) it->t53c--;
    if (it->tc3c) it->tc3c--;
    if (it->t688) it->t688--;
    if (it->tc38) it->tc38--;
    if (it->t2e4) it->t2e4--;
    if (it->t2bc) it->t2bc--;
    switch (it->state) {
    case 0: item_coin_s0_exec(it, c, rng); it->s0_n++; break;
    case 12: changed = item_bound_exec(it, carry_y); if (!changed) it->s12_n++; else if (it->state == 0) item_coin_enter0(it, c, rng); break;
    case 16:   /* (acc11) in a claw: the Crane Default's update main+0x10554b0, as an item's; back to state 0 through the Basic
                  handler: Fall's enter (chamber.h ch_coin_take) */
        changed = item_held_exec(it); if (changed != 1) it->s16_n++; if (changed == 2) changed = 0;
        if (changed && it->state == 0) item_coin_enter0(it, c, rng);
        break;
    default: it->gap |= ITEM_GAP_STATE; break;
    }
    if (!changed) it->state_n++;
    it->x = carry_x + it->x; it->y = carry_y + it->y;
    if (ITEM_HELD_CARRY || it->state != 16 || ((it->f524 & 0x10080000u) == 0x80000u && (it->f658 & 1))) item_integrate(it, 0.0f, 0.0f);   /* (acc11) as item_step_pre: main+0x1290e30 */
    else if (it->carry != 0.0f && (it->f524 & 0x1400390u)) { it->carry = 0.0f; it->carry_n = 0; }
}
/* the coin's sensors (collision object +0x1050, read in the dumps: feet {-2.8, 2.8} at y + 1, head {-2.8, 2.8} at
   y + 15.9, sides at x -+ 6, y + 8 (a point); attribute flags 0x6000000). solid.h has its feet at y + 0, so the query
   runs with the coin 1 px higher (the feet's place) and the offsets less one; 1.0 is exact on these values */
static inline void item_coin_sensors(const Item *it, SolidSensors *s) {
    s->has_g = 0; s->gx = s->gy = 0.0f; s->self_id = (int)it->serial; s->ow_margin = 1;
    s->head_hw = 2.8f; s->upd = it->upd; s->gstat1 = it->gstat1; s->place_dy = -1.0f;   /* (solid4: places are 1 px below the query's) */
    s->last_owner = it->on_id > 0 ? it->on_id : 0;   /* (acc7) the last feet record's owner, solid.h */
    s->head_last = it->hown > 0 ? it->hown : 0;   /* (acc16) solid_head_take */
    s->half_w = 6.0f; s->foot_w = 2.8f; s->flags = 0x6000000u;
    s->side_lo = 7.0f; s->side_hi = 7.0f; s->head = 14.9f;
}
#ifndef ITEM_COIN_SIDES
#define ITEM_COIN_SIDES 0     /* (acc12: was 1, from the creation record only) the coin's sensors' mask words +0x398 + 0xc * dir are
                                 0x200000 in every query: main+0x1078ab0, called first thing in the query main+0x1079e20, sets
                                 them (seen in every record after the creation one of all 10 dumped coins, states 0, 4, 12), so
                                 main+0xe20970 refuses the carriers' sides (+0x268 0x500000, bit 22) as for items: a carrier's
                                 side never stops, pushes or launches a coin from inside its query; only the hit phase throws */
#endif
/* the note block's launch (vtable +0x1f8 -> main+0x1290900): vy = the parameter table's +0xd80, 4.6 for the coin
   (read in the heap dump; +0xda0 with +0x523 bit 1, also 4.6); otherwise as item_note_launch */
static inline void item_coin_note_launch(Item *it) {
    if (!(it->f658 & 8u)) { it->f524 &= ~0x100000u; return; }
    if (it->f524 & 0x1000u) return;
    it->f524 &= 0xffe7ffffu;
    if (it->t2bc < 6) it->t2bc = 5;
    it->f658 &= 0xfffffffffffffe30ull;
    it->vy = 4.6f;
    it->f528 |= 0x4000u;
}
/* the coin's collision query: as item_collide (note blocks included, with the coin's launch speed) and with the
   squash test (bob.h's: returns solid_squash) */
static inline int item_coin_collide(Item *it, float px, float py, const SolidTiles *T, const SolidTop *top, int ntop,
                                    const SolidBox *box, int nbox, const SolidSide *side, int nside,
                                    BobBlocks *B, int t, uint32_t rider) {
    SolidSensors sn; SolidHit h; int gl = -1, sq;
    item_coin_sensors(it, &sn);
    sn.has_g = 1; sn.gx = it->gx; sn.gy = it->gy;
    sn.ow_margin = !(it->f658 & 0x1000000u) || ((it->f658 & 0x2000000u) && (!ITEM_OWM_SHAPE || it->hown <= 0));   /* (acc16) ITEM_OWM_SHAPE */
    if (!it->on_box) { for (int i = ntop - 1; i >= 0; i--) if (top[i].id == it->on_id) { gl = i; break; } }   /* (the last: speed only) */
    else for (int i = nbox - 1; i >= 0; i--) if (box[i].id == it->on_id) { gl = 1000 + i; break; }
    int stl = (int)((it->f658 >> 38) & 1u);   /* (solid4) as item_collide */
    it->f660 = it->f658; it->f658 = 0;
    float ey = it->y + 1.0f;               /* the feet's place before the query (bob_block_touch_at) */
    if (!ITEM_COIN_SIDES) nside = 0;
    solid_query(T, top, ntop, box, nbox, side, nside, it->side_last, gl, it->feet_last, &sn, px, py + 1.0f, stl ? px : it->x, (stl ? py : it->y) + 1.0f, &h);
    if (h.stuck) it->f658 |= 1ull << 38;
    it->feet_link = (ITEM_STUCK_NOLINK && h.stuck) ? 0 : item_feet_link(h.y - 1.0f, it->qy, stl ? py : it->y); it->qy = h.y - 1.0f; it->hdec = h.hdec; it->hown = h.hit_owner[2];
    it->x = h.x; it->y = h.y - 1.0f; it->gstat1 = h.gstat1;
    sq = solid_squash(&h);
    uint32_t tdone = 0;
    if ((h.flags & SOLID_GROUND) && !(h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) && B) {
        for (int tx = h.ground_tl; tx <= h.ground_tr; tx++) if (solid_tile(T, tx, h.ground_row) == SOLID_T_NOTE) {
            int k = bob_block_touch_at(B, t, tx, rider, &it->gap, ey);
            if (tx >= 0 && tx < 32) tdone |= 1u << tx;
            if (k == 1 || k == 2) item_note_hold(it);
            if (k >= 2) item_coin_note_launch(it);
        }
    }
    {   int k = bob_note_box_touch_m(B, t, &h, box, rider, &it->gap, tdone);   /* (acc14) a note block's own box chosen (07bf880900 coin 352, 2,834) */
        if (k == 1 || k == 2) item_note_hold(it);
        if (k >= 2) item_coin_note_launch(it); }
    it->on_id = -1; it->feet_last = (h.flags & SOLID_GROUND) ? 1 : 0;
    it->side_last[0] = h.side_id[0] >= 0 ? h.side_id[0] : ((h.flags & SOLID_WALL_R) ? (SOLID_SIDE_TIE && h.hit_owner[0] > 0 ? -1000 - h.hit_owner[0] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    it->side_last[1] = h.side_id[1] >= 0 ? h.side_id[1] : ((h.flags & SOLID_WALL_L) ? (SOLID_SIDE_TIE && h.hit_owner[1] > 0 ? -1000 - h.hit_owner[1] : -2) : -1);   /* (acc16: a box owner for solid_side_tie) */
    if ((h.flags & SOLID_GROUND) && it->vy <= 0.0f) {
        it->f658 |= 1u;
        if (h.flags & (SOLID_ON_TOP | SOLID_ON_BOX)) { it->f658 |= 0x102u; it->f658 &= ~8ull; }
        else it->f658 &= ~0xaull;
        if (SOLID_GNOTE && h.gnote) it->f658 |= 8u;   /* (acc17) the ground's kind is 0x1b */
        it->land_vy = it->vy; it->vy = 0.0f;
    }
    it->on_spring = 0;
    if (h.flags & SOLID_ON_TOP) { it->on_id = top[h.ground_top].id; it->on_spring = top[h.ground_top].kind == 0x24; }
    if (h.flags & SOLID_ON_BOX) it->on_id = box[h.ground_box].id;
    it->gx = h.gx; it->gy = h.gy; it->on_box = (h.flags & SOLID_ON_BOX) ? 1 : 0; it->on_pt = h.gpt;
    if (h.flags & SOLID_CEIL) { it->f658 |= 0x1000000u | ((h.flags & SOLID_CEIL_OW) ? 0x2000000u : 0u); it->ceil_vy = it->vy; if (it->vy > 0.0f) it->vy = 0.0f; }
    if (h.flags & SOLID_WALL_L) { it->f658 |= 0x1000u; if (it->vx < 0.0f) it->f658 |= 0x4000u; }
    if (h.flags & SOLID_WALL_R) { it->f658 |= 0x2000u; if (it->vx > 0.0f) it->f658 |= 0x4000u; }
    if ((it->dir == 0 && (h.flags & SOLID_WALL_R)) || (it->dir == 1 && (h.flags & SOLID_WALL_L))) it->f658 |= 0x4000u;
    if (it->f524 & 0x80000u) it->f658 |= 7u;
    if ((it->f524 & 0x101000u) == 0x100000u) it->f658 |= 0xbu;
    if (!(it->f658 & 2u) && (it->f660 & 2u) && !(it->f524 & 0x1400390u)) it->carry = it->plat_dx;
    item_carry_after(it);
    return sq;
}
/* after the enemy base update (main+0x135f740): the life; returns 1 when the coin asks to be deleted this update */
static inline int item_coin_life(ItemCoin *c) {
    int v = c->life;
    if (v == 0) return 1;
    c->life = v - 1;
    return v < 0xb5 && v - 1 == 0;
}
/* the spring's throw of an enemy rider (vtable +0x1c8 = main+0x128c950): vy = the parameter table's +0xd10, 4.6 for
   the coin (read in the heap dump; +0xd30 when +0x520 bit 25, also 4.6) */
static inline void item_coin_spring_launch(Item *it) {
    if (!(it->f524 & 0x80000u)) return;
    it->f524 &= 0xffe7ffffu; it->f528 |= 0x4000u; it->f658 &= 0xfffffffffffffe30ull; it->f660 |= 7u; it->vy = 4.6f;
}

#ifdef __cplusplus
}
#endif
#endif
