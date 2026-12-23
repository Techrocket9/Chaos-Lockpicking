/* chamber.h: one trial of 3V8-C74-BMF's chamber, every moving actor stepped by its model, in the game's frame
   order (claw.md / item.md "Update order"). See chamber.md for what is the game's, what is this course's, what is
   checked and where the model gives up. C99 / C++ / CUDA, header only, no allocation, no written globals, no
   library calls beyond fmaf, sqrtf, fabsf (and floorf from the parts). Build with -O2 -ffp-contract=off.

   Interface (chamber_stub.h): trial_init(Trial *, mask), trial_step(Trial *, n) -> 1 when over, trial_result().
   mask: springs for tile x 4..22 in bits 0..18, P-switches for tile x 4..22 in bits 19..37.
   trial_step_hit() is the same frame with the hit phase's decisions given by the caller (chamber_check.c takes
   them from the game's dumps until hit.h covers them all). */
#ifndef CHAMBER_H
#define CHAMBER_H
#include <stdint.h>
#include <math.h>
#ifndef CH_FN
#ifdef __CUDACC__
#define CH_FN __host__ __device__ static inline
#else
#define CH_FN static inline
#endif
#endif
#include "bob.h"
#include "item.h"
#include "claw.h"
#include "crush.h"
#include "hit.h"
#include "chamber_init.h"

/* chamber_init.h must match the parts' structs (regenerate it with chamber_initgen.c when they change) */
typedef char ch_init_bob_size_ok[(CH_INIT_BOB_SIZE <= sizeof(Bob)) ? 1 : -1];   /* fields added at the end of Bob since the blobs were made start at 0 */
typedef char ch_init_item_size_ok[(CH_INIT_ITEM_SIZE == sizeof(Item)) ? 1 : -1];
#define CH_FIRST    2198            /* the first update the trial runs (items start at the end of 2200, see below) */
#define CH_SWITCH   4930            /* the track P-switch is pressed on this update [C] (crush.md) */
#define CH_FLIP     4931            /* the Bob-ombs see the flip on this update (dump label): the crush pass */
#ifndef CH_END
#define CH_END      4952            /* (acc6) the last update run (dump label): deaths after the flip count too (chamber.md
                                       "acc6 round"). On the standard route (RIGHT from 4,940) the chamber's actors last
                                       move on 4,952 (the live log's 4,951) and stand still in pipe B from then on.
                                       Checked against the game to 4,956 (LOCK_TRIAL_TICKS=2760, runs/acc6c_trace) */
#endif
/* (acc13) late deaths: the model runs past the old end, to the last update of the P-switch's time, for a trial that can
   still matter (chamber.md "acc13 round"). A player who waits in the chamber before pipe B gets them (played run
   runs/wait_0a92204201: a death on 5,171 counted, 22/24 against 20/24 without the wait); the trial server's
   LOCK_TRIAL_TICKS=3280 runs to 5,476 with Mario waiting. With CH_LATE 0 the model stops at CH_END as before. */
#ifndef CH_LATE
#define CH_LATE 1
#endif
#ifndef CH_LATE_END
#define CH_LATE_END 5476            /* (acc13) the last update run when a trial runs on (dump label): the trial server's end with
                                       LOCK_TRIAL_TICKS=3280, six updates after the switch ends */
#endif
#define CH_UNFLIP   5470            /* (acc13) the coin blocks are coins again from this update on (dump label) [C]: the P-switch
                                       pressed on 4,930 lasts 540 updates (seen in every long trace: things standing on a coin
                                       block fall from 5,470; 1540004384@1 spring 238) */
#ifndef CH_LATE_NEED
#define CH_LATE_NEED 13             /* (acc13) a trial short of five counted at CH_END runs on only if the lit tiles it frees there
                                       plus 4 for each Bob-omb still in play (no blast frees more than 4 lit tiles: centre
                                       (18,86)) reach this many: 13, it could still win */
#endif
/* (2026-12-11) THE EARLY STOP (off by default; chsearch builds it with -DCH_HOPELESS=1). A win needs all 13 lit tiles
   freed, and only a parachute Bob-omb's explosion frees one (ch_bob_die: cr_blast is the only writer of the lit bits);
   a knocked-out Bob-omb (bob_on 3) is counted but frees nothing, and each Bob-omb dies once. So a trial whose unfreed
   lit tiles need more explosions (hopeless.h, the fewest over every centre, 5 for all 13) than there are Bob-ombs not
   yet counted (CH_NBOB - dead) can never win, and stays so: an explosion lowers the need by at most one and takes one
   Bob-omb, a knock-out takes one and lowers nothing. The test is made at each death (before its loose coins are made)
   and knock-out before the flip, only while no loose coin exists (ncoin 0): the loose coins are the gameplay
   generator's only users whose draws enter the state (the squash draws are thrown away), so up to then the trial's
   path is the same from every generator state, and a trial stopped there is hopeless from every state chsearch's
   second runs could try. A stopped trial ends with that update; its result word has CH_RES_STOP (bit 20). */
#ifndef CH_HOPELESS
#define CH_HOPELESS 0
#endif
#if CH_HOPELESS
#include "hopeless.h"
#define CH_RES_STOP 0x100000u
#endif
#if CH_LATE
#define CH_LAST     CH_LATE_END
#else
#define CH_LAST     CH_END
#endif
#define CH_UPDATES  (CH_LAST - CH_FIRST + 1)
#define CH_NBOB     5
#define CH_NITEM    40              /* 0: spring 229 (claw 228's), 1: spring 238 (claw 237's), 2..: dropped items */
#define CH_MARIO_X  8.0f            /* Mario stands here in every trial [C] (claw.md) */
#define CH_MARIO_Y  1408.0f

/* give-up reasons (Trial.gave): the trial leaves the chamber model and must go to the game */
#define CH_GU_PART     1u           /* a part's gap flag (bob.gap, item.gap) */
#define CH_GU_CLAW     2u           /* claw.h's CLAW_EV_REFUSE */
#define CH_GU_RIDERBIT 4u           /* a note block touched by an actor without a rider bit (more than 27 items) */
#define CH_GU_BLAST    8u           /* another Bob-omb within reach of an explosion (what it does: not settled) */
#define CH_GU_PUSH     16u          /* more than CH_MAXPAIR overlapping spring pairs in one hit phase (never seen) */
#define CH_GU_HELDITEM 32u          /* an item let go by a claw in a way the model has no rule for */
#define CH_GU_CEIL     64u          /* a spring throw under a low ceiling (vy 2.75: main+0x13b9dc0 not ported) */
#define CH_GU_COIN     128u         /* (CH_COIN_GIVEUP only, off: refuse a trial whose early explosion takes a coin; the coin
                                       actor is modelled now, CH_COINS) */
#define CH_GU_CRUSHQ   512u         /* the crush query's answer rests on an actor's shape tied with a coin (tie order not read) */
#define CH_GU_COINEV   256u         /* a loose coin met something its port has no rule for (see ch_coin_update) */
#ifndef CH_LOS_SOLID
#define CH_LOS_SOLID 1
#endif
#ifndef CH_COINS
#define CH_COINS 1                  /* the loose coins (profile 75) are modelled (item.h item_coin_*; item.md) */
#endif
#define CH_NCOIN 15
#ifndef CH_PBLOCK
#define CH_PBLOCK 1       /* (acc13) the course's two P-blocks (solid_static 135 = tile (2,86), 141 = (0,87); kind 0x2b, the flipped kind:
                             object id 79 with flag 0x4) are open while the switch is on (T->coins bit 31 from CH_FLIP to CH_UNFLIP) and
                             crush what is inside when the switch ends (the crush test at CH_UNFLIP, ch_crush_q's P-block case).
                             Seen in the long traces: Bob-ombs walk into (2,86) and die on 5,470 at x 39.4..40.6, y 1375.81 */
#endif
#ifndef CH_COIN_FLIP
#define CH_COIN_FLIP 1    /* (acc12) a loose coin on a coin tile at the flip dies (ch_coin_update; main+0x1290e30 -> main+0xd853f0, 0x128d330) */
#endif
#ifndef CH_THROW_PAIR
#define CH_THROW_PAIR 1   /* (acc12) a carrier's throw on equal centres follows the pair order (hit.h hit_carrier_throw; main+0xe28e20, 0x13dbc40) */
#endif
/* (acc17) CH_COIN_DEAD [G]: a loose coin squashed or crushed while a claw holds it is, like a dead Bob-omb or a crushed
   item, still an actor in state 4 for one more update (its delete request +0x52 is set on that update): the claw's
   second half follows it on the death frame, and on the next frame the claw lets go with the cooldown (main+0x10bece0:
   state != 16; +0x608 = 30). The model had the coin gone at once, so the claw's hand was left where the swing put it
   and no cooldown ran: the claw's state differed from then on (seen only when it next takes something). Dumped:
   1dda208000@3 coin 325 / claw 228 at 3,122 / 3,123 (runs/acc17d8_trace: coin +0x400 = 4 at 3,122 and 3,123 with +0x52 =
   1 on 3,123, gone on 3,124; claw +0x5d4 = 1 at 3,122, +0x608 = 29 at 3,123); 1b65500880 coin / claw 237 at 4,281.
   Trial.coin_born is negative for such a coin: minus the frame it died. */
#ifndef CH_COIN_DEAD
#define CH_COIN_DEAD 1
#endif
#if SOLID_OPP_STALE
#define CH_OPP(T, TL, A, I) (TL).T.opp = &(T)->A[I];
#define CH_OPP0(T, K) (T)->opp_coin[K] = 0;
#else
#define CH_OPP(T, TL, A, I)
#define CH_OPP0(T, K)
#endif
#ifndef CH_COIN_HELD_CRUSH
#define CH_COIN_HELD_CRUSH 1
#endif
#ifndef CH_SRODE_LINK
#define CH_SRODE_LINK 1   /* (acc17) +0x530 bit 5's riders are the linked ones: see ch_frame */
#endif
#ifndef CH_ITEM_DEAD
#define CH_ITEM_DEAD 1    /* (acc13) a crushed item is still there for its claw on the next update (ch_find) */
#endif
#ifndef CH_COIN_CLAW
#define CH_COIN_CLAW 1                /* (acc11) the claws take loose coins (ch_view kind 2, ch_coin_take / _let_go) */
#endif
/* the gameplay random generator at the start of a trial (the oracle's fork; the coins are its only users here):
   runs/heap1_trace/heap_2400.bin (trial 0000000000@901, nothing else draws) stepped back 901 times; every coin
   speed in 10 game coins is a later draw of it (item.md "The loose coin") */
#define CH_RNG0 {0x8d5daa95u, 0x3ddacac9u, 0x90c70c48u, 0xa07a9056u}
#ifndef CH_PDUP
#define CH_PDUP 1                     /* (acc15) two P-switches at one place under a ceiling: both are deleted (ch_pswitch_dup) */
#ifndef CH_PDUP_GONE
#define CH_PDUP_GONE 1                /* frames after the hit phase that asked the delete until it is out of play (1: from the next frame) */
#endif
#endif
#ifndef CH_COIN_FORGET
#define CH_COIN_FORGET 1              /* (acc15) a loose coin forgets its last claw by distance (ch_coin_update) */
#endif
#ifndef CH_COIN_GIVEUP   /* off by default: it refuses 23% of the 3+ set (696 of 3,000; 47% of those were exact) */
#define CH_COIN_GIVEUP 0
#endif

#define CH_ORDP 16                  /* (acc13) the order pairs kept (Trial.ordp) */
#ifndef CH_ORD_NEAR
#define CH_ORD_NEAR 56.0f           /* (acc13) a tied pair further apart than this in x is not noted (see ch_order_note) */
#endif
#ifndef CH_ORD_PAIRS
#define CH_ORD_PAIRS 1              /* (acc13) note the order pairs (0: not, speed only) */
#endif
typedef struct ChItem {             /* what the chamber keeps about an item beyond item.h */
    uint8_t  on, last;              /* in play; the last claw (0 none, 1 = 228, 2 = 237) */
    uint8_t  carried, free;         /* held by a claw; let go while touching nothing (WaitInAir follows) */
    uint8_t  wait;                  /* WaitInAir's count (state object +0x68) */
    float    sx, sy;                /* its place at the end of the last frame (+0x304, its shapes' "before") */
    float    spress;                /* the spring's press then */
    uint8_t  breg;                  /* P-switch: the box is registered */
    float    box[4], boxp[4];       /* the box now and at its previous registration */
    uint64_t riders;                /* spring: the rider list (bit i: Bob-omb i, bit 8 + j: item j) */
    int32_t  srode;                 /* +0x530 bit 5: a spring stood on it at the end of the last frame (claw take test) */
    float    psx, psy, pspress;     /* the place (and press) at the end of the frame before last: a top's "before" while its
                                       owner has not updated yet this frame (acc9) */
    uint8_t  upd_done;              /* it has updated in this frame */
    int32_t  prank;                 /* its rank in the last frame's update order (rank_item then) */
    uint8_t  a17ac;                 /* spring: +0x17ac as the end of its own update left it (main+0x13b8430's end; acc9) */
    uint16_t dead;                  /* (acc13) the update it was crushed on (state 4; the actor lives through the next update) */
    uint16_t pdel;                  /* (acc15) P-switch: the frame in whose hit phase its delete was asked (CH_PDUP), 0 none */
    uint64_t son;                   /* the springs (bit = item index) standing on it at the end of the last frame */
} ChItem;

typedef struct Trial {
    int32_t  t;                     /* the next update to run */
    uint64_t mask;
    Bob      bob[CH_NBOB];
    uint8_t  bob_on[CH_NBOB];       /* 1 alive and in play, 2 dead (counted, exploding), 3 knocked out by an explosion (counted in dead, not in die_t: acc10) */
    int32_t  blast_n[CH_NBOB];      /* a dead Bob-omb's explosion box: hit phases left (16 from its death update) */
    uint8_t  bob_last[CH_NBOB];     /* the Bob-omb's last claw (1: 228, 2: 237, 0 none), as ChItem.last (claw.md) */
    int32_t  bob_t2a8[CH_NBOB];     /* the hit component's +0x2a8: 8 after the "same place" touch rule, counted down in its update */
    int32_t  bob_t2e0[CH_NBOB];     /* the enemy's +0x2e0: set by a P-switch's bounce (15 side, 25 top if 0), counted down in its update */
    float    bob_px[CH_NBOB];       /* x at the start of its update this frame (+0x304 during the hit phase) */
    float    bob_qy[CH_NBOB];       /* the y its last query ended at (item.h's Item.qy) */
    uint8_t  bob_link[CH_NBOB];     /* its last query linked it into its feet shape's rider list (Item.feet_link) */
    Claw     claw[2];               /* 0: 228, 1: 237 */
    uint8_t  claw_on[2];
    Carrier  car[2];                /* 0: 258, 1: 260 */
    uint8_t  car_on[2];
    uint8_t  car_prank[2];          /* (acc17) the carriers' ranks in the last frame's update order (solid.h SOLID_PREV_RANK; in the padding after car_on) */
    float    car_sx[2], car_sy[2];
    HitSlots slots[2];
    Item     item[CH_NITEM];
    ChItem   ci[CH_NITEM];
    int32_t  nitem;
    int32_t  rank_item[CH_NITEM], rank_car[2];   /* this frame's update order of items and carriers (SolidTop.upd) */
    BobBlocks blocks;
    uint32_t coins;                 /* crush.h's coin bits */
    uint64_t brk;                   /* (acc10) the coin blocks an explosion broke from the flip on: 4 bits a coin, the frames
                                       its block actor (profile 43, state Break) still takes a feet touch (ch_brk_*) */
    int32_t  dead;
    int32_t  die_t[CH_NBOB];        /* each Bob-omb's death: the update (dump label; the game's log says one less), 0 alive */
    float    die_x[CH_NBOB], die_y[CH_NBOB];
    uint32_t gave;
    int32_t  gave_t; float gave_dx, gave_dy;
    /* the loose coins (profile 75): made by an explosion before the switch, one per coin tile it takes */
    Item     coin[CH_NCOIN];
    ItemCoin cc[CH_NCOIN];
    uint8_t  coin_on[CH_NCOIN];     /* 1 in play, 0 gone (deleted, squashed) */
    uint8_t  coin_held[CH_NCOIN];   /* (acc11) held by a claw (its carry component's +0x28) */
    uint8_t  coin_last[CH_NCOIN];   /* (acc11) its last claw (0 none, 1 = 228, 2 = 237), as ChItem.last */
    int32_t  coin_born[CH_NCOIN];   /* the frame it was made (it updates from the next) */
    float    coin_sx[CH_NCOIN], coin_sy[CH_NCOIN];   /* +0x304/+0x308: its place at the end of its last update */
    int32_t  ncoin;
    uint8_t  late;                  /* (acc13) 1: the trial runs on past CH_END (decided at its end: ch_late_worth) */
    uint8_t  dead_end;              /* (acc13) dead at CH_END */
    uint32_t res_end;               /* (acc13) the result word at CH_END (trial_result's answer when the late part gives up) */
    uint8_t  ordp[CH_ORDP][2];      /* (acc13) pairs of items (indices) whose creation order could enter a decision (ch_order_note) */
    uint8_t  nordp, ordovf;         /* how many; 1: more than CH_ORDP were found (the list is incomplete) */
    uint8_t  perm[CH_NITEM];        /* (acc13, creation order) perm[j0] = the index of the item that holds the serial item j0
                                       holds in the standard order (identity unless trial_init_order permuted the serials) */
#if SOLID_OPP_STALE
    uint16_t opp_item[CH_NITEM], opp_bob[CH_NBOB], opp_coin[CH_NCOIN];   /* (acc17, off: solid.h SOLID_OPP_STALE) each mover's head records as its last query left them (SolidTiles.opp) */
#endif
    uint32_t rng[4];                /* the gameplay random generator */   /* the first give-up: its update and (CH_GU_BLAST) the other Bob-omb's offset */
#if CH_HOPELESS
    int32_t  hl_t;                  /* (CH_HOPELESS) the update on which the trial was found hopeless (it ends with it), 0 not */
#endif
} Trial;
#if CH_HOPELESS
/* (CH_HOPELESS) the early stop's rule: coins as T->coins (a set bit is a tile not freed), dead as T->dead */
CH_FN int ch_hopeless(uint32_t coins, int dead) { return (int)HOPELESS_NEED[coins & CR_LIT] > CH_NBOB - dead; }
#endif

/* serials [C] (the same in every trial: the 38 items exist in their ?-blocks from 2197) */
CH_FN uint32_t ch_item_serial(int prof, int tx) {
    if (prof == 48) return tx == 22 ? 143u : 108u + 2u * (uint32_t)(tx - 4);
    return tx == 4 ? 181u : 146u + 2u * (uint32_t)(22 - tx);
}
/* +0x26c of a dropped item on the standard route [C]: (acc13) read in the trial server's base (runs/acc5a_trace/0400a00011.mem
   at 2,197, all 38 items): left (1) for the P-switches of tile x 4, 5, 8, 11, 14, 17, 20 and the spring of 22. (Was P-switches 8
   and 17 only: the others' facing had changed no result in 1,198 trials of the new 9-block and 10b sets.) What sets it is
   not read (chamber.md "acc13, second part"): it depends on how the blocks were hit (timing between neighbouring hits),
   so trial_init_order_dir takes it as an input */
#ifndef CH_DIR_TABLE
#define CH_DIR_TABLE 1   /* (acc13) 1: the game's table above; 0: the old one (P-switches 8, 17, spring 22) */
#endif
CH_FN uint32_t ch_item_dir(int prof, int tx) {
    if (prof == 49 && (tx == 8 || tx == 17)) return 1u;
    if (CH_DIR_TABLE && prof == 49 && (tx == 4 || tx == 5 || tx == 11 || tx == 14 || tx == 20)) return 1u;
    if (prof == 48 && tx == 22) return 1u;
    return 0u;
}
CH_FN void ch_copy(void *dst, const unsigned char *src, unsigned n) { unsigned char *d = (unsigned char *)dst; for (unsigned i = 0; i < n; i++) d[i] = src[i]; }

/* (acc16) THE P-SWITCHES' FACING AFTER THE FORK [G, dumped: runs/acc16d4_trace/1cf578c004@88.mem, all items 2,197..2,612].
   ch_item_dir is the facing +0x26c in the row of 2,197 (the all-hit base: its flip at 2,197 used the flags of 2,196, when
   every block's item was there). From the fork's first query on, the items of the blocks not chosen are gone, and a
   P-switch sitting on its block row (y 1,952, boxes on) records a side wall only where the NEIGHBOURING P-switch (tile x
   -+ 1, same row) is chosen: the neighbours' boxes, +0x658 bit 12 (left) / 13 (right), bit 14 when it faces that wall
   (item_collide, main+0x1079e20); every update's state 0 then turns it round when bit 14 was set (item_s0_exec). Rows
   2,197 .. 2,199 both neighbours' boxes are there; in 2,200 the items rise and their boxes go off in the update order (y
   ties: P-switches by serial descending = tile x ascending), so each sees only its right neighbour. The course's walls:
   tile 4's left from 2,199 (as item_drop_init's special case had it); tile 22's right taken the same way (NOT SEEN: 146
   was not chosen in the dump). The springs (row 124) record no neighbour walls (dump: flags 0 for 136 / 138, tiles 18
   / 19). item_drop_init is the row of 2,200, so this sets dir = facing(2,200), +0x658 = the flags of 2,200, +0x660 =
   those of 2,199. Checked on the dump: every chosen P-switch's facing in rows 2,197 .. 2,203 (13 of them). Seen: the
   model's 164 (tile 13) faced right, its left neighbour gone, the game's left: the model's turned at 2,610 against
   P-switch 162 and lost its kept speed -0.8 (1cf578c004, 21fba68000: acc15's "x stall"). */
#ifndef CH_PDIR_NEIGH
#define CH_PDIR_NEIGH 1
#endif
CH_FN void ch_pswitch_facing(Trial *T, uint64_t mask) {
    for (int j = 2; j < T->nitem; j++) { Item *it = &T->item[j]; int tx, d; uint32_t F = 0, Fp = 0;
        if (it->prof != 49) continue;
        tx = ((int)it->x - 8) >> 4; d = (int)ch_item_dir(49, tx);
        {   int ln = tx > 4 && (mask >> (19 + tx - 5) & 1), rn = tx < 22 && (mask >> (19 + tx - 3) & 1);
            for (int t = 2197; t <= 2200; t++) {
                int L, R;
                if (t > 2197 && (F & 0x4000u)) d ^= 1;
                L = (t < 2200 && ln) || (tx == 4 && t >= 2199); R = rn || (tx == 22 && t >= 2199);
                Fp = F; F = (L ? 0x1000u : 0u) | (R ? 0x2000u : 0u);
                if ((d == 0 && R) || (d == 1 && L)) F |= 0x4000u;
            } }
        it->dir = (uint32_t)d; it->carry = d ? -0.0f : 0.0f;
        it->f658 = F; it->f660 = Fp;
        it->side_last[0] = (F & 0x2000u) ? -2 : -1; it->side_last[1] = (F & 0x1000u) ? -2 : -1;
    }
}
CH_FN void trial_init(Trial *T, uint64_t mask) {
    unsigned char *p = (unsigned char *)T;
    for (unsigned i = 0; i < sizeof *T; i++) p[i] = 0;
    T->t = CH_FIRST; T->mask = mask; T->coins = CR_ALL;
    { const uint32_t r0[4] = CH_RNG0; for (int i = 0; i < 4; i++) T->rng[i] = r0[i]; }
    bob_blocks_init(&T->blocks);
    for (int j = 0; j < CH_NITEM; j++) T->perm[j] = (uint8_t)j;
    T->nitem = 2;
    for (int k = 0; k < 38; k++) if (mask >> k & 1) {
        int prof = k < 19 ? 48 : 49, tx = 4 + (k % 19), j = T->nitem++;
        item_drop_init(&T->item[j], prof, tx, ch_item_dir(prof, tx), ch_item_serial(prof, tx));
        T->ci[j].on = 1; T->ci[j].sx = T->item[j].x; T->ci[j].sy = T->item[j].y;
        T->ci[j].psx = T->ci[j].sx; T->ci[j].psy = T->ci[j].sy;
    }
#if CH_PDIR_NEIGH
    ch_pswitch_facing(T, mask);
#endif
}

/* (acc11) the same trial from another state of the gameplay generator: the trial server's "name@k" (lockhook.c steps
   the sead::Random at LOCK_TRIAL_RNG k times after the fork, before the first update), i.e. CH_RNG0 stepped k times.
   trial_init(T, mask) is trial_init_k(T, mask, 0). */
CH_FN void trial_init_k(Trial *T, uint64_t mask, uint32_t k) {
    trial_init(T, mask);
    for (uint32_t i = 0; i < k; i++) (void)item_rng_next(T->rng);
}

/* (acc13) the order the blocks were hit in (chamber.md "The creation order"). The game numbers the items in the order
   they are made, which is the order their blocks are hit (played run runs/order_swap_s11_12: spring 12 hit before 11
   gets the lower serial), and every order the model takes between two items of one profile comes from their serials:
   the update order's base (ch_order: newest first within a profile, before the y sort), and through it rank_item (the
   y sort's ties, the hit phase's list places and pair order, the claws' sensor order, the carriers' slot order, the
   shapes' cell-list order SolidTop.upd / SolidBox.upd). So a creation order is the standard trial with the chosen
   springs' serials (and the chosen P-switches') handed out again: the item hit first gets the lowest of its group's
   serials. srank[i]: the creation rank (0 = hit first) of the i-th chosen spring in the standard order (left to right,
   tile x ascending); prank[i]: of the i-th chosen P-switch in the standard order (right to left, tile x descending).
   Ranks are a permutation of 0 .. n - 1 within each group (not checked). The identity is trial_init_k exactly. Springs
   always before P-switches (the route's rows; their serials stay below every P-switch's). */
/* (acc13) the same with each chosen item's facing given: sdir[i] / pdir[i] (0 right, 1 left) for the i-th chosen spring /
   P-switch in the standard order, as srank / prank; a null pointer keeps the standard table (ch_item_dir) for that group */
CH_FN void trial_init_order_dir(Trial *T, uint64_t mask, uint32_t k, const uint8_t *srank, const uint8_t *prank, const uint8_t *sdir, const uint8_t *pdir);
CH_FN void trial_init_order(Trial *T, uint64_t mask, uint32_t k, const uint8_t *srank, const uint8_t *prank) {
    trial_init_order_dir(T, mask, k, srank, prank, 0, 0);
}
CH_FN void trial_init_order_dir(Trial *T, uint64_t mask, uint32_t k, const uint8_t *srank, const uint8_t *prank, const uint8_t *sdir, const uint8_t *pdir) {
    int js[19], jp[19], ns = 0, np = 0; uint32_t ss[19], sp[19];
    trial_init_k(T, mask, k);
    for (int j = 2; j < T->nitem; j++) { if (T->item[j].prof == 48) { js[ns] = j; ss[ns++] = T->item[j].serial; } else { jp[np] = j; sp[np++] = T->item[j].serial; } }
    /* springs: index order = standard order, serials ascending; P-switches: index order is tile x ascending, the
       standard order is its reverse, and the serials ascend along the standard order */
    /* the facing as item_drop_init sets it (+0x26c and the sign of the zero carry, item.h) */
    if (sdir) for (int i = 0; i < ns; i++) { Item *it = &T->item[js[i]]; it->dir = sdir[i] & 1u; it->carry = it->dir ? -0.0f : 0.0f; }
    if (pdir) for (int i = 0; i < np; i++) { Item *it = &T->item[jp[np - 1 - i]]; it->dir = (pdir[i] & 1u) && it->x != 72.0f; it->carry = it->dir ? -0.0f : 0.0f; }   /* (tile 4: the wall turns it to 0 on 2199, item_drop_init) */
    for (int i = 0; i < ns; i++) T->item[js[i]].serial = ss[srank[i]];
    for (int i = 0; i < np; i++) T->item[jp[np - 1 - i]].serial = sp[np - 1 - prank[i]];
    for (int i = 0; i < ns; i++) T->perm[js[srank[i]]] = (uint8_t)js[i];
    for (int i = 0; i < np; i++) T->perm[jp[np - 1 - prank[i]]] = (uint8_t)jp[np - 1 - i];
}
CH_FN void ch_order_add(Trial *T, int ja, int jb) {
    int lo = ja < jb ? ja : jb, hi = ja < jb ? jb : ja, f = 0;
    for (int q = 0; q < T->nordp; q++) if (T->ordp[q][0] == lo && T->ordp[q][1] == hi) f = 1;
    if (!f) { if (T->nordp < CH_ORDP) { T->ordp[T->nordp][0] = (uint8_t)lo; T->ordp[T->nordp][1] = (uint8_t)hi; T->nordp++; } else T->ordovf = 1; }
}
/* (acc13) the ranks of permutation number p (0 .. n! - 1; 0 = identity) of n items, Lehmer code, for a driver that
   enumerates orders: rank[i] for i = 0 .. n - 1 */
CH_FN void ch_perm_ranks(uint32_t p, int n, uint8_t *rank) {
    uint8_t left[19]; for (int i = 0; i < n; i++) left[i] = (uint8_t)i;
    for (int i = 0; i < n; i++) { uint32_t f = 1; for (int q = 2; q < n - i; q++) f *= (uint32_t)q;
        uint32_t d = n - i > 1 ? p / f : 0; if (n - i > 1) p %= f;
        rank[i] = left[d]; for (int q = (int)d; q < n - i - 1; q++) left[q] = left[q + 1]; }
}

/* ---------------- the shapes other actors meet (solid.h) ---------------- */
#define CH_MAXSH 48
typedef struct ChShapes { SolidTop top[CH_MAXSH]; SolidBox box[CH_MAXSH]; SolidSide side[CH_MAXSH]; int ntop, nbox, nside; } ChShapes;
#ifndef CH_BOB_OX
#define CH_BOB_OX T->bob_px[idx]   /* +0x304 in the claw's second half: the Bob-omb's x before its own move this frame */
#endif
#ifndef CH_HELD_BOX
#ifndef CH_SWITCH_BLOCKS
#define CH_SWITCH_BLOCKS 0  /* (acc6: 0, the coin blocks are solid_static.h's coin shapes from the flip on; 1: the old SolidBox stand-ins of 4,931) */
#endif
#ifndef CH_ITEM_CRUSH_SPRING
#define CH_ITEM_CRUSH_SPRING 1
#endif
#ifndef CH_SPRING_RELEASE
#define CH_SPRING_RELEASE 1
#endif
#ifndef CH_ITEM_CRUSH
#define CH_ITEM_CRUSH 1    /* springs and P-switches crushed by the coin blocks on the switch frame */
#endif
#ifndef CH_BUMP_HEADOWN
#define CH_BUMP_HEADOWN 1   /* the stack bump's head-owner test (main+0x12941e0; acc9) */
#endif
#ifndef CH_TOP_PREV
#define CH_TOP_PREV 1   /* a top's before for an owner not yet updated this frame (acc9) */
#endif
#ifndef CH_RIDE_ORDER
#define CH_RIDE_ORDER 1   /* which of an item owner's updates rides its rider (acc9) */
#endif
#ifndef CH_17AC_END
#define CH_17AC_END 1   /* +0x17ac as the spring's own update left it (acc9) */
#endif
#ifndef CH_17AC_READ
#define CH_17AC_READ 1
#endif
#ifndef CH_BUMP_348
#define CH_BUMP_348 1
#endif
#ifndef CH_BOXPREV_PLACE
#define CH_BOXPREV_PLACE 1
#endif
#ifndef CH_SENSOR_READ
#define CH_SENSOR_READ 1   /* an item's claw sensor registered as main+0x136bc50 has it */
#endif
#ifndef CH_SPRING_KIND5
#define CH_SPRING_KIND5 1  /* the spring's scan: items and coins are kind 5 (enemy refusals; a listed one not held is held again) */
#endif
#ifndef CH_FEET_LINK
#define CH_FEET_LINK 1  /* a rider rides its feet shape only while its last query linked it (item.h item_feet_link) */
#endif
#define CH_HELD_BOX 0   /* (acc8: 0. Was 1, a fit: "a held P-switch has its box on". The game turns the box on only at the take, main+0x136e5e0 (the state-16 object's P-switch override, vtable main+0x29332a8 +0x28) -> box on main+0x135e180, which does nothing while +0xd29 > 0; nothing in state 16 changes the mode, and the exit (+0x40 = main+0x136e6a0 -> 0x10554c0, P-switch +0x5c0 = 0x13e91f0: animation) does not touch the box. item.h item_ev_claw_take has that call.) */
#endif
#ifndef CH_CLAW_ORDER
#define CH_CLAW_ORDER 1
#endif
#ifndef CH_LIST_TOUCH
#ifdef SOLID_HAS_FTOP
#define CH_LIST_TOUCH 1   /* needs SolidHit.ftop (solid.h, Wanted (mach4 a)) */
#else
#define CH_LIST_TOUCH 0
#endif
#endif
#ifndef CH_OWNER_ON
#define CH_OWNER_ON(it) item_contact_owner(it)   /* what the owner stood on at its last query (top or box; 0: a tile or nothing); (acc14) kept through a stuck query: item.h ITEM_STUCK_OWNER */
#endif
/* item j's shapes as ch_shapes registers them: *s (*nt = 1) and *b (*nb = 1), each only when there is room (the
   caller's count against CH_MAXSH: has_b) */
CH_FN void ch_item_shapes(const Trial *T, int j, SolidTop *s, SolidBox *b, int has_b, int *nt, int *nb) {
        const Item *it = &T->item[j]; const ChItem *c = &T->ci[j];
        *nt = 0; *nb = 0;
        if (it->prof == 49 && (it->box_mode != 1 || (CH_HELD_BOX && c->carried))) goto box;   /* a P-switch's top is registered exactly while its box is
                                                               off (item.md, 0110820000 229 at 4,042) */
        *nt = 1;
        s->x = it->x; s->y = it->y; s->px = c->sx; s->py = c->sy; s->ox = 0.0f; s->pox = 0.0f; s->margin = 4.0f; s->id = (int)it->serial;
        s->crush = 0; s->odx = it->x - c->sx; s->ody = it->y - c->sy; s->upd = T->rank_item[j]; s->pupd = c->prank;
        s->owner_on = CH_OWNER_ON(it);   /* what the owner stood on at its last query: a mover ignores the shapes of what stands on it (solid.md, main+0xe207b0) */
        if (it->prof == 48) { s->sx0 = -8.0f; s->sx1 = 8.0f; s->sy = 13.5f; s->oy = -it->press; s->poy = -c->spress; s->kind = 0x24; }
        /* a top's "before" (shape +0x298 -> its own copy, written with "now" in the owner's update; seen in a 0x5800
           dump, 000300d285 spring 238 at 3,921: now 1474.09 = y, before 1463.21 = +0x308) stays the owner's place at the
           start of its last update until it updates again: for an owner later in this frame that is the end of the
           frame before last (acc9: 000300d285 P-switch 170 at 3,922 lands on spring 238's top, 238 1.25 px above it in
           the x 56 column, by the margin test against where the top was). Held items keep the old rule (solid.md: seen) */
        else { s->sx0 = -8.0f; s->sx1 = 8.0f; s->sy = 0.0f; s->oy = 16.0f; s->poy = 16.0f; s->kind = 0; }
        if (CH_TOP_PREV && !c->upd_done && !c->carried) { s->px = c->psx; s->py = c->psy; s->odx = it->x - c->psx; s->ody = it->y - c->psy; if (it->prof == 48) s->poy = -c->pspress; }
        s->psx0 = s->sx0; s->psx1 = s->sx1; s->psy = s->sy;
        solid_top_cells(s, s->hc);   /* (speed only: solid.h SOLID_HOT) */
    box:
        if (it->prof == 49 && c->breg && has_b) {
            *nb = 1;
            b->L = c->box[0]; b->B = c->box[1]; b->R = c->box[2]; b->T = c->box[3];
            b->pL = c->boxp[0]; b->pB = c->boxp[1]; b->pR = c->boxp[2]; b->pT = c->boxp[3];
            b->id = (int)it->serial; b->crush = 15; b->odx = it->x - c->sx; b->ody = it->y - c->sy; b->owner_on = CH_OWNER_ON(it); b->upd = T->rank_item[j]; b->pupd = c->prank; b->hdec = it->hdec;
            solid_box_cells(b, b->hc);   /* (hkupd: by the caller, once the list is complete) */
        }
}
/* carrier k's top and two sides */
CH_FN void ch_car_shapes(const Trial *T, int k, SolidTop *s, SolidSide *side2) {
        int id = k == 0 ? 258 : 260;
        s->x = T->car[k].tr.x; s->y = T->car[k].tr.y; s->px = T->car_sx[k]; s->py = T->car_sy[k];
        s->ox = s->oy = s->pox = s->poy = 0.0f; s->sx0 = s->psx0 = -7.0f; s->sx1 = s->psx1 = 7.0f; s->sy = s->psy = 16.0f;
        s->margin = 4.0f; s->kind = 0; s->id = id; s->crush = 0; s->odx = s->x - s->px; s->ody = s->y - s->py; s->upd = T->rank_car[k]; s->pupd = T->car_prank[k]; s->owner_on = 0;
        solid_top_cells(s, s->hc);
        for (int d = 0; d < 2; d++) { SolidSide *e = &side2[d];
            e->x = s->x; e->y = s->y; e->px = s->px; e->py = s->py; e->ox = e->oy = e->pox = e->poy = 0.0f;
            e->margin = 4.0f; e->id = id; e->dir = d; e->fx = e->pfx = d == 0 ? -4.0f : 4.0f;
            e->fy0 = e->pfy0 = 0.0f; e->fy1 = e->pfy1 = 16.0f; e->crush = 3; e->odx = s->odx; e->ody = s->ody; }
}
CH_FN void ch_shapes_ix(const Trial *T, ChShapes *S, int skip_item, signed char *ti, signed char *bi) {   /* ti, bi: item j's top / box index, -1 none (or 0) */
    S->ntop = S->nbox = S->nside = 0;
    for (int j = 0; j < T->nitem; j++) {
        int nt, nb;
        if (ti) { ti[j] = -1; bi[j] = -1; }
        if (!T->ci[j].on || j == skip_item || S->ntop >= CH_MAXSH) continue;
        ch_item_shapes(T, j, &S->top[S->ntop], &S->box[S->nbox], S->nbox < CH_MAXSH, &nt, &nb);
        if (ti) { ti[j] = nt ? (signed char)S->ntop : -1; bi[j] = nb ? (signed char)S->nbox : -1; }
        S->ntop += nt; S->nbox += nb;
    }
#if CH_SWITCH_BLOCKS
    /* from 4,931 every coin still in the tile map is a solid tile (main+0xe25b80: kind 5 answers 0x08100008 while
       *(main+0x2bf8d58)+0x28 is set; chamber.md "The switch frame"): passed as 16 x 16 boxes that do not move (a
       stand-in for solid.h's static tiles: id 9000 + coin, no owner; "Wanted from the parts") */
    if (T->t == CH_FLIP) { const signed char CT[CR_NCOIN][2] = CR_COIN_TILES;
        for (int q = 0; q < CR_NCOIN; q++) if ((T->coins >> q & 1) && S->nbox < CH_MAXSH) { SolidBox *b = &S->box[S->nbox++];
            b->L = b->pL = (float)(CT[q][0] * 16); b->B = b->pB = (float)(CT[q][1] * 16); b->R = b->pR = b->L + 16.0f; b->T = b->pT = b->B + 16.0f;
            b->id = 9000 + q; b->crush = 0; b->odx = b->ody = 0.0f; b->owner_on = 0; b->upd = 0; b->pupd = 0; b->hdec = 0; solid_box_cells(b, b->hc); } }
#endif
#if SOLID_NOTE_BOX
    /* (acc14) the note blocks whose actor is out, from its first update (age 1) to its last (16): their boxes (solid.h
       SOLID_NOTE_BOX; bob.h bob_note_box_y). Ages 0 (made, or set off again, earlier in this frame) and 17 have the box
       at rest, where the floor polyline keeps every record it shares with it: not listed (the lists built at the
       frame's start and later agree). Placed by the block's update, before every item, coin and Bob-omb (upd -1). */
    for (int tx = BOB_NOTE_X0; tx <= BOB_NOTE_X1 && S->nbox < CH_MAXSH; tx++) {
        int a = T->t - T->blocks.tile[tx].t0; SolidBox *b; float y, py;
        if (T->blocks.tile[tx].t0 == BOB_BLOCK_IDLE || a < 1 || a > 16) continue;
        b = &S->box[S->nbox++]; y = bob_note_box_y(a); py = bob_note_box_y(a - 1);
        b->L = b->pL = (float)(tx * 16); b->R = b->pR = b->L + 16.0f; b->B = y; b->T = y + 16.0f; b->pB = py; b->pT = py + 16.0f;
        b->id = SOLID_NOTE_BOX_ID0 + tx; b->crush = 0; b->odx = 0.0f; b->ody = b->T - b->pT; b->owner_on = 0; b->upd = -1; b->pupd = -1; b->hdec = 0;
        solid_box_cells(b, b->hc);
    }
#endif
    for (int k = 0; k < 2; k++) if (T->car_on[k] && S->ntop < CH_MAXSH && S->nside + 1 < CH_MAXSH) ch_car_shapes(T, k, &S->top[S->ntop++], &S->side[(S->nside += 2) - 2]);
    for (int i = 0; i < S->nbox; i++) solid_box_kupd(&S->box[i], solid_box_rank(S->top, S->ntop, &S->box[i]));   /* (speed only: solid.h SOLID_HOT) */
}
CH_FN void ch_shapes(const Trial *T, ChShapes *S, int skip_item) { ch_shapes_ix(T, S, skip_item, 0, 0); }
/* the chamber's tiles [C] (item.md "Tiles", bob_check.c): rows 80..127, columns 0..29 */
#define CH_TW 30
#define CH_TY0 80
#define CH_TH 48
CH_FN int ch_tile_code(int tx, int ty) {
    if (ty <= 82) return SOLID_T_SOLID;
    if (ty >= 125) return SOLID_T_SOLID;
    if (ty <= 97) { if (tx <= 2 || tx >= 24) return SOLID_T_SOLID; return ty == 83 ? SOLID_T_NOTE : SOLID_T_EMPTY; }
    if (ty <= 99 && tx >= 4 && tx <= 22) return SOLID_T_ONEDOWN;
    if (tx <= 3) return SOLID_T_SOLID;
    if (tx >= 23 && !(ty >= 119 && ty <= 122 && tx <= 24)) return SOLID_T_SOLID;
    return SOLID_T_EMPTY;
}
/* The table of ch_tile_code is the same every update, so it is a constant: chamber_tiles.h, written by
   chamber_tilegen.c from ch_tile_code itself (speed only; CH_NO_TILE_TAB builds it each update as before). */
#ifndef CH_NO_TILE_TAB
#include "chamber_tiles.h"
typedef struct ChTiles { SolidTiles T; } ChTiles;
CH_FN void ch_tiles(ChTiles *c) { c->T.code = CH_TILE_TAB; c->T.w = CH_TW; c->T.h = CH_TH; c->T.ty0 = CH_TY0; c->T.blk = 0; c->T.nout = 0; c->T.ostk = 0; c->T.opp = 0; }
#else
typedef struct ChTiles { uint8_t code[CH_TW * CH_TH]; SolidTiles T; } ChTiles;
CH_FN void ch_tiles(ChTiles *c) {
    for (int ty = CH_TY0; ty < CH_TY0 + CH_TH; ty++) for (int tx = 0; tx < CH_TW; tx++) c->code[(ty - CH_TY0) * CH_TW + tx] = (uint8_t)ch_tile_code(tx, ty);
    c->T.code = c->code; c->T.w = CH_TW; c->T.h = CH_TH; c->T.ty0 = CH_TY0; c->T.blk = 0; c->T.nout = 0; c->T.ostk = 0; c->T.opp = 0;
}
#endif

/* ---------------- what a claw sees of the thing it holds (claw.h's ClawItem) ---------------- */
/* (speed only) the index of the item with this serial, -1 none (in play or not): ch_item_serial's inverse over the
   trial's mask (item j >= 2 is the (j - 1)-th chosen block, trial_init), the claws' springs 229 and 238 items 0 and 1;
   confirmed against the item's own serial. Replaces scans of every item's serial. */
CH_FN int ch_popc64(uint64_t v) { v = v - ((v >> 1) & 0x5555555555555555ull); v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
    v = (v + (v >> 4)) & 0x0f0f0f0f0f0f0f0full; return (int)((v * 0x0101010101010101ull) >> 56); }
CH_FN int ch_item_of_serial(const Trial *T, int32_t serial) {
    int j = -1, k = -1;
    if (serial == 229) j = 0; else if (serial == 238) j = 1;
    else if (serial >= 108 && serial <= 142 && !(serial & 1)) k = (serial - 108) / 2;          /* springs, tx 4..21 */
    else if (serial == 143) k = 18;                                                          /* spring, tx 22 */
    else if (serial >= 146 && serial <= 180 && !(serial & 1)) k = 19 + (22 - (serial - 146) / 2) - 4;   /* P-switches, tx 22..5 */
    else if (serial == 181) k = 19;                                                          /* P-switch, tx 4 */
    if (k >= 0) { if (!(T->mask >> k & 1)) return -1; j = T->perm[2 + ch_popc64(T->mask & ((1ull << k) - 1))]; }
    if (j < 0 || j >= T->nitem || (int32_t)T->item[j].serial != serial) return -1;
    return j;
}
CH_FN int ch_find(const Trial *T, int32_t serial, int *kind) {   /* kind 0 item, 1 Bob-omb */
    { int j = ch_item_of_serial(T, serial); if (j >= 0 && (T->ci[j].on || (CH_ITEM_DEAD && T->ci[j].dead && T->t <= T->ci[j].dead + 1))) { *kind = 0; return j; } }
    /* (acc13, CH_ITEM_DEAD) a crushed item (state 4) is in the live log on its death update and the next, gone on the
       one after (every crushed spring and P-switch of the long traces: 1540004384@1, 0a92204201): its claw sees it in
       state 4 on its next update and lets go with the cooldown (main+0x10bece0: state != 16), as for a dead Bob-omb.
       1540004384@1: claw 237's spring 122 crushed at 4,931; the game's claw takes nothing at 4,933, the model's (empty
       since 4,932 without the cooldown) took P-switch 152 */
    /* a dead Bob-omb (state 4, its explosion: the actor lives 17 more updates) or a knocked-out one still exists: its
       claw's second half follows it and the claw lets go of it on its next update with the cooldown (0200100408 at
       3,344: Bob-omb 221 squashed while claw 237 held it; the hand at its place, +0x608 = 29 at 3,345) */
    for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] >= 1 && 221 + i == serial) { *kind = 1; return i; }
    if (CH_COIN_CLAW && serial >= 600 && serial < 600 + T->ncoin && (T->coin_on[serial - 600] || (CH_COIN_DEAD && T->coin_born[serial - 600] < 0 && T->t <= 1 - T->coin_born[serial - 600]))) { *kind = 2; return serial - 600; }   /* (acc11) a loose coin; (acc17) CH_COIN_DEAD: or one squashed in the last frame */
    return -1;
}
CH_FN void ch_view(const Trial *T, int kind, int idx, ClawItem *v) {
    /* every field 0 (field by field: the byte loop that did this was a large part of the frame; speed only) */
    v->ox = 0.0f; v->b52e = 0; v->ride_x = v->ride_y = 0.0f; v->b52f = 0; v->b537 = 0; v->b330 = 0; v->f32c = 0;
    v->x = v->y = v->vx = v->vy = 0.0f; v->f658 = 0; v->b52a = 0; v->state = 0; v->ride_flag = 0; v->off20 = v->off24 = 0.0f;
    v->carried = 0; v->sensor = 0; v->b523 = 0; v->b530 = 0; v->last_claw = 0;
    v->can_take = 1; v->keep = 30.0f; v->cx = 0.0f; v->cy = 8.0f; v->off24 = -34.0f;
    if (kind == 0) {
        const Item *it = &T->item[idx]; const ChItem *c = &T->ci[idx];
        v->x = it->x; v->y = it->y; v->vx = it->vx; v->vy = it->vy; v->ox = c->sx;
        v->f658 = (uint32_t)it->f658; v->b52a = (uint8_t)(it->f528 >> 16); v->state = it->state;
        v->ride_flag = (uint8_t)it->feet_last; v->off20 = -22.0f;
        v->carried = c->carried; v->sensor = !c->carried && it->state != 4; v->b523 = (uint8_t)(it->f520 >> 24);
        /* the claw sensor's registration, main+0x136bc50 [2026-11-15, mach2]:
           nothing at all with +0x52a bit 4; the sensor only when not +0x521 bit 2, not +0x52a bit 3, the state not 3, 4,
           5, 14, 15 or 16 and +0x2a4 == 0 (not kept: 0 in the dumps), outside the editor and 3D World (true here) */
        if (CH_SENSOR_READ) v->sensor = !c->carried && !(it->f520 & 0x400u) && !(it->f528 & 0x180000u) && it->state != 3 && it->state != 4
                                        && it->state != 5 && it->state != 14 && it->state != 15 && it->state != 16;
        v->b530 = c->srode > 0 ? 0x20 : 0;
        v->last_claw = c->last == 1 ? 228 : c->last == 2 ? 237 : 0;
        if (!c->on) { v->state = 4; v->f658 = (uint32_t)(it->f658 & 0x580000000ull); v->carried = 0; v->sensor = 0; }   /* (acc13) crushed: as a dead Bob-omb */
    } else if (kind == 2) {
        /* (acc11) a loose coin: the same carry component and claw sensor as an item (claw.md, chamber.md "mach4 round"):
           sensor actor+0x1ef8 (0, 16) / (16, 16), kind 3, mask 0x100000, registered by main+0x136bc50 under the items'
           conditions (and not in the frame it is made); held 22 below the hand (comp+0x20 = -22, seen 0810081000 and
           3160440900); +0x2f8 / +0x2fc = (0, 8) (dumps); no +0x6e8 object, so +0x530 bit 5 stays 0 */
        const Item *it = &T->coin[idx];
        v->x = it->x; v->y = it->y; v->vx = it->vx; v->vy = it->vy; v->ox = T->coin_sx[idx];
        v->f658 = (uint32_t)it->f658; v->b52a = (uint8_t)(it->f528 >> 16); v->state = it->state;
        v->ride_flag = (uint8_t)it->feet_last; v->off20 = -22.0f;
        v->carried = T->coin_held[idx]; v->b523 = (uint8_t)(it->f520 >> 24);
        v->sensor = !T->coin_held[idx] && T->coin_born[idx] < T->t && !(it->f520 & 0x400u) && !(it->f528 & 0x180000u) && it->state != 3 && it->state != 4
                    && it->state != 5 && it->state != 14 && it->state != 15 && it->state != 16;
        v->last_claw = T->coin_last[idx] == 1 ? 228 : T->coin_last[idx] == 2 ? 237 : 0;
        if (!T->coin_on[idx]) { v->state = 4; v->f658 = (uint32_t)(it->f658 & 0x580000000ull); v->carried = 0; v->sensor = 0; }   /* (acc17) squashed: as a dead Bob-omb or item */
    } else {
        const Bob *b = &T->bob[idx];
        v->x = b->x; v->y = b->y; v->vx = b->vx; v->vy = b->vy; v->ox = CH_BOB_OX;
        v->f658 = (uint32_t)b->f658; v->b52a = (uint8_t)(b->f528 >> 16); v->state = b->state;
        v->ride_flag = (uint8_t)b->feet_last; v->off20 = -21.0f;
        v->carried = b->state == 16 && b->s16_sub == 1; v->sensor = !v->carried && b->state != 4; v->b523 = (uint8_t)(b->f520 >> 24);
        v->last_claw = T->bob_last[idx] == 1 ? 228 : T->bob_last[idx] == 2 ? 237 : 0;
        if (T->bob_on[idx] != 1) {   /* dead or knocked out: state 4; the state change main+0x1296da0 keeps only +0x658 &
                                        0x580000000 once state 4's enter (main+0x1081e20) has set +0x524 bit 4 */
            v->state = 4; v->f658 = (uint32_t)(b->f658 & 0x580000000ull); v->carried = 0; v->sensor = 0; }
    }
}

/* ---------------- an item's side of the claw: item.h (item_ev_claw_take / _release, item_held_exec) ---------------- */
CH_FN void ch_item_take(Trial *T, int j, int claw) { item_ev_claw_take(&T->item[j]); T->ci[j].carried = 1; (void)claw; }
CH_FN void ch_item_let_go(Trial *T, int j, int claw) { T->ci[j].carried = 0; T->ci[j].last = (uint8_t)(claw + 1); item_ev_claw_release(&T->item[j]); }
/* (acc11) a loose coin in a claw: its state-16 object is the coin's Crane handler (vtable main+0x2931848 over the Crane
   Default main+0x28b39d0): its enter stops the life (+0x121c =
   0, chamber.h ch_coin_update: no life step in state 16) and runs the Crane Default's enter main+0x10553d0 (Carried, as
   an item's: item_ev_claw_take); its update is the Crane Default's main+0x10554b0 (item_held_exec). Back to state 0 it
   enters the Basic handler (+0x121c = 1 again, then Fall's enter with the state before 16: vy 0, the count kept, a
   direction draw: item_coin_enter0). Seen in 3160440900 (coin 326 taken at 2,970, let go 3,107, life 174 throughout). */
CH_FN void ch_coin_take(Trial *T, int k, int claw) { item_change_state(&T->coin[k], 16); T->coin_held[k] = 1; (void)claw; }
CH_FN void ch_coin_let_go(Trial *T, int k, int claw) {
    Item *it = &T->coin[k];
    T->coin_held[k] = 0; T->coin_last[k] = (uint8_t)(claw + 1);
    if (CH_COIN_DEAD && !T->coin_on[k]) return;   /* (acc17) a squashed coin (state 4 in the game): nothing more, and no draw */
    if (it->state != 16) return;
    if (!(it->f658 & 0xc000cull) && !(it->f528 & 0x80000u)) it->claw_free = 1;
    else { item_change_state(it, 0); item_coin_enter0(it, &T->cc[k], T->rng); }
}

/* ---------------- the hit phase's decisions ---------------- */
#define CH_MAXEV 32
#define CH_MAXPAIR 96
typedef struct ChHit {
    int32_t nthrow; struct { int32_t kind, idx; uint32_t dir; int32_t car; } thr[CH_MAXEV];   /* kind 0 item, 1 Bob-omb; car: which carrier */
    int32_t nbounce; struct { int32_t idx; float ex; int32_t strong, keep, side; } bnc[CH_MAXEV];   /* items */
    uint32_t bob_touch;                                                                 /* bit i: "touched another enemy" */
    uint32_t bob_blast;                                                                 /* bit i: knocked out by an explosion */
    uint32_t bob_t2a8_set;                                                              /* bit i: +0x2a8 = 8 (hit.h same-place rule) */
    int32_t npush; struct { int32_t idx; float x, y; } push[CH_MAXEV];                  /* springs' +0x17a4 */
    int32_t cand[2]; float cand_d[2];                                                   /* claws' candidates (serial, 0 none) */
    int32_t t2e0[CH_NBOB];                                                              /* Bob-ombs' new +0x2e0 (-1: unchanged) */
} ChHit;
/* an item thrown by a carrier's side (item_check.c's ev_side_throw: the enemy base's 0x128c9f0 -> 0x1052180) */
CH_FN void ch_item_side_throw(Item *it, uint32_t dir) { item_side_throw(it, dir); }   /* (acc12: the body moved to item.h) */
CH_FN void ch_hit_apply(Trial *T, const ChHit *h) {
    for (int e = 0; e < h->nthrow; e++) {
        if (h->thr[e].kind == 1) { if (T->bob_on[h->thr[e].idx] == 1) bob_ev_side_throw(&T->bob[h->thr[e].idx], h->thr[e].dir); }
        else if (h->thr[e].kind == 2) { int k = h->thr[e].idx; if (T->coin_on[k]) { ch_item_side_throw(&T->coin[k], h->thr[e].dir); item_coin_throw_keep(&T->cc[k], h->thr[e].dir); } }
        else if (T->ci[h->thr[e].idx].on) { Item *it = &T->item[h->thr[e].idx]; if (it->state == 16) { T->ci[h->thr[e].idx].carried = 0; } ch_item_side_throw(it, h->thr[e].dir); }
    }
    for (int e = 0; e < h->nbounce; e++) item_ev_enemy_bounce(&T->item[h->bnc[e].idx], h->bnc[e].ex, h->bnc[e].strong, h->bnc[e].keep, h->bnc[e].side);
    for (int i = 0; i < CH_NBOB; i++) if ((h->bob_touch >> i & 1) && T->bob_on[i] == 1) bob_ev_touch_enemy(&T->bob[i]);
    for (int e = 0; e < h->npush; e++) { T->item[h->push[e].idx].push_in_x = h->push[e].x; T->item[h->push[e].idx].push_in_y = h->push[e].y; }
    for (int k = 0; k < 2; k++) if (T->claw_on[k] && !T->claw[k].hold) { if (h->cand[k]) claw_hit_set(&T->claw[k], h->cand[k], h->cand_d[k]); }
    for (int i = 0; i < CH_NBOB; i++) if (h->t2e0[i] >= 0) T->bob_t2e0[i] = h->t2e0[i];
    /* (acc10) a knock-out counts on the game's counter (coordinator, full runs runs/second388: the counter goes up for a
       Bob-omb knocked away by a blast though the death log, which hooks main+0x128e8f0, never sees it). Read: the reaction
       applier main+0x123b1c0, which the knock-out goes through (main+0x123a500), calls main+0x128ebd0 -> main+0x128ee30,
       the same defeat notice the death function main+0x128e8f0 calls; the counter's increment itself was not found. So
       T->dead counts it (trial_result), die_t does not (the benchmarks compare with the death log); it frees no tiles */
    for (int i = 0; i < CH_NBOB; i++) if ((h->bob_blast >> i & 1) && T->bob_on[i] == 1) { T->bob_on[i] = 3; T->dead++; }
#if CH_HOPELESS
    if (!T->hl_t && T->t < CH_FLIP && T->ncoin == 0 && ch_hopeless(T->coins, T->dead)) T->hl_t = T->t;   /* the early stop (above) */
#endif
    for (int i = 0; i < CH_NBOB; i++) if (h->bob_t2a8_set >> i & 1) T->bob_t2a8[i] = 8;
}
/* the decisions from hit.h (trial_step): carriers' throws, P-switches bouncing off Bob-ombs, the spring-spring push,
   Bob-omb against Bob-omb, the claws' candidates with the line of sight. The order of the pairs is not modelled
   (hit.md). */
/* +0x17ac is 0 when the spring stands on a shape whose owner is of class main+0x2869eb8 (main+0x13b8430's end): a
   spring's top (taking carriers too made 5,000 trials worse: 31.1% against 36.4%) */
CH_FN int ch_on_springy(const Trial *T, const Item *it) {
    if (it->on_id < 0 || it->on_box) return 0;
    { int j = ch_item_of_serial(T, it->on_id); if (j >= 0 && T->ci[j].on) return T->item[j].prof == 48; }
    return 0;
}
/* (acc13) a claw candidate replaced by an item at exactly the same distance: the order of the two decides (ch_order_note) */
CH_FN void ch_order_claw_tie(Trial *T, const Claw *c, int j, float d) {
    int i = c->held ? ch_item_of_serial(T, c->held) : -1;
    if (i >= 2 && j >= 2 && i != j && c->cand_d == d && T->item[i].prof == T->item[j].prof && T->ci[i].sy == T->ci[j].sy) ch_order_add(T, i, j);
}
CH_FN void ch_hit_decide(Trial *T, ChHit *h) {
    HitBox cb[2], ob; int left;
    h->nthrow = h->nbounce = h->npush = 0; h->bob_touch = 0; h->cand[0] = h->cand[1] = 0; h->cand_d[0] = h->cand_d[1] = 0.0f;
    for (int i = 0; i < CH_NBOB; i++) h->t2e0[i] = -1;
    h->bob_blast = 0; h->bob_t2a8_set = 0;
    for (int e = 0; e < CH_NBOB; e++) if (T->bob_on[e] == 2 && T->blast_n[e] > 0) {   /* explosions (hit.h hit_box_blast) */
        HitBox xb, bb; hit_box_blast(&xb, T->bob[e].x, T->bob[e].y, 221 + e);   /* (the actor's place: its death place, or where its claw's second half put it) */
        for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) { hit_box_bobomb(&bb, T->bob[i].x, T->bob[i].y, 221 + i); if (hit_bob_blast(&xb, &bb)) h->bob_blast |= 1u << i; }
    }
    for (int k = 0; k < 2; k++) if (T->car_on[k]) hit_box_carrier(&cb[k], T->car[k].tr.x, T->car[k].tr.y, k == 0 ? 258 : 260);
    for (int k = 0; k < 2; k++) if (T->car_on[k]) {
        for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1 && h->nthrow < CH_MAXEV) {
            const Bob *b = &T->bob[i]; HitThrowee o;
            hit_box_bobomb(&ob, b->x, b->y, 221 + i);
            o.x = b->x; o.x_prev = T->bob_px[i]; o.state = b->state; o.t2e4 = b->t2e4; o.tc38 = b->tc38; o.f520 = b->f520; o.f524 = b->f524; o.f528 = b->f528; o.f52c = 0;
            if (hit_carrier_throw(&cb[k], &ob, &T->slots[k], &o, &left, CH_THROW_PAIR)) { h->thr[h->nthrow].kind = 1; h->thr[h->nthrow].idx = i; h->thr[h->nthrow].dir = left ? 1u : 0u; h->thr[h->nthrow].car = k; h->nthrow++; }
        }
        for (int j = 0; j < T->nitem; j++) if (T->ci[j].on && h->nthrow < CH_MAXEV) {
            const Item *it = &T->item[j]; HitThrowee o;
            if (it->prof == 48) hit_box_spring(&ob, it->x, it->y, (int)it->serial); else hit_box_pswitch(&ob, it->x, it->y, (int)it->serial);
            o.x = it->x; o.x_prev = T->ci[j].sx; o.state = it->state; o.t2e4 = it->t2e4; o.tc38 = it->tc38; o.f520 = it->f520; o.f524 = it->f524; o.f528 = it->f528; o.f52c = 0;
            if (hit_carrier_throw(&cb[k], &ob, &T->slots[k], &o, &left, CH_THROW_PAIR && T->rank_car[k] < T->rank_item[j])) { h->thr[h->nthrow].kind = 0; h->thr[h->nthrow].idx = j; h->thr[h->nthrow].dir = left ? 1u : 0u; h->thr[h->nthrow].car = k; h->nthrow++; }
        }
        /* loose coins: collider actor+0x18b8 (dumps): offset (0, 8), half 7 x 7, kind 13, mask 0x40900a, flags 8 (list +0x28:
           tested after the main list), callback main+0x136b9a0 (acts only on a partner of second kind 10: never here). Of
           the chamber's colliders only the carriers' side (kind 15, mask with bit 13) meets it; the throw test is the
           coin's vtable +0x1e8 = main+0x135fed0 (main+0x128cae0's, and not with +0x658 bit 34) */
        for (int c = 0; c < T->ncoin; c++) if (T->coin_on[c] && T->coin_born[c] < T->t && h->nthrow < CH_MAXEV) {
            const Item *it = &T->coin[c]; HitThrowee o;
            if (it->f658 >> 34 & 1) continue;
            hit_box(&ob, it->x, it->y, 0.0f, 8.0f, 7.0f, 7.0f, 13, 0x40900aull, (int)it->serial);
            o.x = it->x; o.x_prev = T->coin_sx[c]; o.state = it->state; o.t2e4 = it->t2e4; o.tc38 = it->tc38; o.f520 = it->f520; o.f524 = it->f524; o.f528 = it->f528; o.f52c = 0;
            if (hit_carrier_throw(&cb[k], &ob, &T->slots[k], &o, &left, CH_THROW_PAIR)) { h->thr[h->nthrow].kind = 2; h->thr[h->nthrow].idx = c; h->thr[h->nthrow].dir = left ? 1u : 0u; h->thr[h->nthrow].car = k; h->nthrow++; }
        }
    }
#ifndef CH_BOUNCE_ORDER
#define CH_BOUNCE_ORDER 1
#endif
    {   /* P-switches bouncing off Bob-ombs. (held by a claw: no bounce; 0 of 192 game bounces in 25 cls40 dumps, cls40
           0010010080 at 3,053.) Every enemy that passes the test gets its +0x2e0 (cls610 0006b10804: 221 and 222
           stacked both get 25 at 2,758) and bounces the item, the last pair's bounce staying.
           CH_BOUNCE_ORDER [mach3]: the pairs are taken in the game's pair order (hit_pair_key: the Bob-omb is the later
           collider, list place 104 - i; the item's place its update rank), not item by item: 0300280000 / 0120698800 at
           2,621, Bob-omb 224 meets P-switches 178 (side) and 181 (top); the game's 178 pair comes first, so its side
           test still sees +0x2e0 = 0 and both bounce; the model took 181 first (its +0x2e0 = 25 refused 178) */
        int np = 0, pj[CH_MAXPAIR], pi[CH_MAXPAIR], done[CH_NITEM]; uint64_t key[CH_MAXPAIR];
        for (int j = 0; j < T->nitem; j++) { done[j] = 0;
            if (!(T->ci[j].on && T->item[j].prof == 49)) continue;   /* (acc8: a held P-switch too; was `&& !carried`, not
                from the code: main+0x135d100 refuses nothing for state 16, and its box is off unless it was on at the take;
                0041121a81 P-switch 180 held by a claw gets vy 0.8 at 3,120) */
            for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) {
                HitBox ib, eb; float qx, qy;
                hit_box_pswitch(&ib, T->item[j].x, T->item[j].y, (int)T->item[j].serial); hit_box_bobomb(&eb, T->bob[i].x, T->bob[i].y, 221 + i);
                if (!hit_meets(&ib, &eb) || !hit_overlap(&ib, &eb, &qx, &qy)) continue;
                if (np >= CH_MAXPAIR) { T->gave |= CH_GU_PUSH; continue; }
                key[np] = CH_BOUNCE_ORDER ? hit_pair_key(&eb, 104 - i, &ib, T->rank_item[j]) : (uint64_t)(j * 8 + i);
                pj[np] = j; pi[np] = i; np++;
            }
        }
        for (int u = 1; u < np; u++) for (int v = u; v > 0 && key[v] < key[v - 1]; v--) {
            uint64_t tk = key[v]; int t1 = pj[v], t2 = pi[v]; key[v] = key[v - 1]; pj[v] = pj[v - 1]; pi[v] = pi[v - 1]; key[v - 1] = tk; pj[v - 1] = t1; pi[v - 1] = t2; }
        for (int u = 0; u < np && h->nbounce < CH_MAXEV; u++) {
            int j = pj[u], i = pi[u], v, strong;
            const Item *it = &T->item[j]; const Bob *b = &T->bob[i]; HitBox ib, eb; HitBouncer bo; HitEnemy e;
            int32_t tm = h->t2e0[i] >= 0 ? h->t2e0[i] : T->bob_t2e0[i];
            hit_box_pswitch(&ib, it->x, it->y, (int)it->serial); hit_box_bobomb(&eb, b->x, b->y, 221 + i);
            bo.prof = 49; bo.box_mode = it->box_mode; bo.y = it->y; bo.state = it->state; bo.f524 = it->f524; bo.d25 = 0;
            e.y = b->y; e.vy = b->vy; e.f524 = b->f524; e.b536 = 0; e.t2e0 = tm;
            v = hit_item_enemy(&ib, &eb, &bo, &e, &strong);
            if (!v) continue;
            h->t2e0[i] = v == 2 ? 15 : (tm == 0 ? 25 : tm);
            {   /* every passing pair calls the bounce (main+0x135c250 overwrites the speed and vy), so the item ends with
                   the LAST pair's: in pair order that is the lowest serial of two Bob-ombs (the old "first in serial
                   order" rule, cls610 0006b10804, is the same thing) */
                int e2 = done[j] ? done[j] - 1 : h->nbounce++;
                h->bnc[e2].idx = j; h->bnc[e2].ex = b->x; h->bnc[e2].strong = strong; h->bnc[e2].keep = 0; h->bnc[e2].side = v == 2;
                done[j] = e2 + 1; }
        }
    }
    {   /* two springs (hit.h hit_spring_spring), in the game's pair order (hit_pair_key: list place = the frame's
           update rank); the later one's callback first; each spring's +0x17a4 sums over its pairs in that order */
        /* (only pairs whose boxes overlap are listed: the list was capped at 32 pairs of every two springs, so with
           9+ springs the late pairs were dropped; 04002251a5 at 2,649, springs 118 and 142 side by side on carrier
           260, 13 springs in play. More than CH_MAXPAIR overlapping pairs: give up) */
        float acc[CH_NITEM]; int has[CH_NITEM], np = 0; uint64_t key[CH_MAXPAIR]; int pj[CH_MAXPAIR], pj2[CH_MAXPAIR];
        for (int j = 0; j < T->nitem; j++) { acc[j] = 0.0f; has[j] = 0; }
        for (int j = 0; j < T->nitem; j++) if (T->ci[j].on && T->item[j].prof == 48)
            for (int j2 = 0; j2 < T->nitem; j2++) if (j2 != j && T->ci[j2].on && T->item[j2].prof == 48 && T->rank_item[j2] < T->rank_item[j]) {
                HitBox a, b; float qx, qy; hit_box_spring(&a, T->item[j].x, T->item[j].y, 0); hit_box_spring(&b, T->item[j2].x, T->item[j2].y, 0);
                if (!hit_overlap(&a, &b, &qx, &qy)) continue;
                if (np >= CH_MAXPAIR) { T->gave |= CH_GU_PUSH; continue; }
                key[np] = hit_pair_key(&a, T->rank_item[j], &b, T->rank_item[j2]); pj[np] = j; pj2[np] = j2; np++;
            }
        for (int u = 1; u < np; u++) for (int v = u; v > 0 && key[v] < key[v - 1]; v--) {   /* sort by key */
            uint64_t tk = key[v]; int t1 = pj[v], t2 = pj2[v]; key[v] = key[v - 1]; pj[v] = pj[v - 1]; pj2[v] = pj2[v - 1]; key[v - 1] = tk; pj[v - 1] = t1; pj2[v - 1] = t2; }
        for (int u = 0; u < np; u++) {
            int j = pj[u], j2 = pj2[u]; HitBox a, b;
            const Item *A = &T->item[j], *Bi = &T->item[j2];
            /* +0x17ac [read 2026-11-15, mach3: the end of main+0x13b8430]: 1 when +0x658 bit 0 is set, then 0 again only
               if the chosen feet record is valid and its shape's owner is of class 0x2869eb8 (a spring's top); no
               feet record needed (0000024018 at 3,585: springs 116 and 136 falling with +0x658 = 7 from a spring's
               hold push apart, +0x17a4 -+4.91). Was: also required a feet record */
            int fa = CH_17AC_END ? T->ci[j].a17ac : CH_17AC_READ ? (A->f658 & 1u) && !(A->feet_last && ch_on_springy(T, A)) : (A->f658 & 1u) && A->feet_last && !ch_on_springy(T, A);
            int fb = CH_17AC_END ? T->ci[j2].a17ac : CH_17AC_READ ? (Bi->f658 & 1u) && !(Bi->feet_last && ch_on_springy(T, Bi)) : (Bi->f658 & 1u) && Bi->feet_last && !ch_on_springy(T, Bi);
            hit_box_spring(&a, A->x, A->y, (int)A->serial); hit_box_spring(&b, Bi->x, Bi->y, (int)Bi->serial);
            if (hit_spring_spring(&a, &b, fa, fb, A->state, Bi->state, &acc[j], &acc[j2])) { has[j] = has[j2] = 1; }
        }
        for (int j = 0; j < T->nitem; j++) if (has[j] && h->npush < CH_MAXEV) { h->push[h->npush].idx = j; h->push[h->npush].x = acc[j]; h->push[h->npush].y = 0.0f; h->npush++; }
    }
    {   /* Bob-omb against Bob-omb (hit.h): the push rule, else the "same place" rule (bit 30 marks it within the
           phase). acc7: the calls in the game's pair order (hit.h hit_pair_key; read main+0xe443c0 / 0xe28af0, hit.md
           "The order of the pairs"): the Bob-ombs are at list places 225 .. 221 (100 + 4 - i), so of a pair the lower
           serial is the later collider s and the call is 0xe28af0(s, p): s's callback, then p's; pairs sorted by
           (s, the rank of p's cell in s's scan, p). Each callback: nothing once its own +0x528 bit 27 is set in this
           phase (main+0x11ff860 0x1201f08: +0x52b bit 3), then the push rule, else the same-place rule, whose timer
           (+0x6b0 state object +0x2a8) is set to 8 whenever the places, the timer, the speeds and the facings pass,
           bits or not (0x12027e0). (Was: each Bob-omb's callbacks in turn, 221 first, partners newest first; 0420b20901,
           24203a0901, 04207a0801: Bob-omb 224's push touches set 223's bit 27 first, so 223 never got the timer.) */
        uint32_t b30 = 0; HitBox bb[CH_NBOB]; uint64_t pk[CH_NBOB * CH_NBOB]; int pa[CH_NBOB * CH_NBOB], np = 0;
        for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) hit_box_bobomb(&bb[i], T->bob[i].x, T->bob[i].y, 221 + i);
        for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) for (int i2 = i + 1; i2 < CH_NBOB; i2++) if (T->bob_on[i2] == 1) {
            uint64_t k = hit_pair_key(&bb[i], 104 - i, &bb[i2], 104 - i2); int q = np++;
            if (k == ~0ull) { np--; continue; }   /* not scanned (they cannot overlap) */
            while (q > 0 && pk[q - 1] > k) { pk[q] = pk[q - 1]; pa[q] = pa[q - 1]; q--; }
            pk[q] = k; pa[q] = i * CH_NBOB + i2;
        }
        for (int u = 0; u < np; u++) for (int role = 0; role < 2; role++) {
            int i = role == 0 ? pa[u] / CH_NBOB : pa[u] % CH_NBOB, i2 = role == 0 ? pa[u] % CH_NBOB : pa[u] / CH_NBOB;
            HitBox a = bb[i], b = bb[i2]; uint32_t dir = T->bob[i].dir, dir2 = T->bob[i2].dir;
            if (h->bob_touch >> i & 1) continue;   /* the callback does nothing once +0x528 bit 27 is set (hit.md; cls610 0012328046 221 at 2,519..2,538) */
            /* a throw in this phase changes the facing only if the carrier's pair comes before this pair (hit.h
               hit_pair_key: list places carriers 0, 1, Bob-omb i at 100 + 4 - i) */
            for (int e = 0; e < h->nthrow; e++) if (h->thr[e].kind == 1 && h->thr[e].idx == i) {
                uint64_t kt = hit_pair_key(&a, 104 - i, &cb[h->thr[e].car], T->rank_car[h->thr[e].car]);
                if (kt < pk[u]) dir = h->thr[e].dir; }
            for (int e = 0; e < h->nthrow; e++) if (h->thr[e].kind == 1 && h->thr[e].idx == i2) {
                uint64_t kt = hit_pair_key(&b, 104 - i2, &cb[h->thr[e].car], T->rank_car[h->thr[e].car]);
                if (kt < pk[u]) dir2 = h->thr[e].dir; }
            if (hit_bob_bob(&a, &b, T->bob[i].vx, dir == 0 ? 1.0f : -1.0f)) { h->bob_touch |= 1u << i; continue; }
            if (hit_bob_same_place(&a, &b, T->bob[i].vx, T->bob[i2].vx, (int)dir, (int)dir2, T->bob_t2a8[i] + (int)(h->bob_t2a8_set >> i & 1) * 8)) {
                if (!(b30 >> i & 1) && !(b30 >> i2 & 1)) { h->bob_touch |= 1u << i; b30 |= 1u << i; }
                h->bob_t2a8_set |= 1u << i;
            }
        }
    }
    {   /* the claws' candidates, with hit.h's line of sight against the carriers' faces */
        /* the line of sight sees the actors' solid faces (claw.md "Can it be taken"; hit.h): the carriers' sides and
           top, the registered P-switch boxes (four faces), the items' tops (CH_LOS_TOPS); never the candidate's own */
        /* CH_LOS_SOLID (default): solid.h's solid_los_blocked, the game's segment query main+0xd84ff0 -> 0xe2d2e0 over
           the static shapes and every registered actor shape (items' tops, P-switch boxes, carriers' tops and sides),
           the candidate's own excluded; else the older hit.h face model */
        HitFace f[6 + 5 * CH_NITEM], g[6 + 5 * CH_NITEM]; int32_t fo[6 + 5 * CH_NITEM]; int nf = 0;
#if CH_LOS_SOLID
        ChShapes LS; int ls = 0;   /* (built when first needed; the faces below are the other model's: speed only) */
#define CH_LS() (ls ? 0 : (ch_shapes(T, &LS, -1), ls = 1))
#else
        for (int k = 0; k < 2; k++) if (T->car_on[k]) { int m = hit_faces_carrier(f + nf, T->car[k].tr.x, T->car[k].tr.y); for (int q = 0; q < m; q++) fo[nf + q] = k == 0 ? 258 : 260; nf += m; }
        for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) {
            const ChItem *c = &T->ci[j]; const Item *it = &T->item[j];
            if (it->prof == 49 && c->breg) {
                f[nf].a = c->box[0]; f[nf].b0 = c->box[1]; f[nf].b1 = c->box[3]; f[nf].vertical = 1; f[nf].dirbit = 1; fo[nf++] = (int32_t)it->serial;
                f[nf].a = c->box[2]; f[nf].b0 = c->box[1]; f[nf].b1 = c->box[3]; f[nf].vertical = 1; f[nf].dirbit = 2; fo[nf++] = (int32_t)it->serial;
                f[nf].a = c->box[1]; f[nf].b0 = c->box[0]; f[nf].b1 = c->box[2]; f[nf].vertical = 0; f[nf].dirbit = 4; fo[nf++] = (int32_t)it->serial;
                f[nf].a = c->box[3]; f[nf].b0 = c->box[0]; f[nf].b1 = c->box[2]; f[nf].vertical = 0; f[nf].dirbit = 8; fo[nf++] = (int32_t)it->serial;
            }
#ifdef CH_LOS_TOPS
            { float ty = it->prof == 48 ? it->y + 13.5f - it->press : it->y + 16.0f;
              f[nf].a = ty; f[nf].b0 = it->x - 8.0f; f[nf].b1 = it->x + 8.0f; f[nf].vertical = 0; f[nf].dirbit = 8; fo[nf++] = (int32_t)it->serial; }
#endif
        }
#endif
        /* the claws are tested against the sensors in list +0x40's order, which is the order the sensors were registered
           in this frame: each actor's update (after its query), so items by the frame's update order (rank_item), then the
           Bob-ombs 225 .. 221 (hit.md "The order of the pairs"); a candidate is replaced unless strictly nearer, so on an
           exact tie the later one wins. 0028380901 at 2,845: Bob-ombs 221, 222, 223 stacked at one place, the game's claw
           237 takes 221 (CH_CLAW_ORDER; before: items by index, Bob-ombs 221 .. 225) */
        int oj[CH_NITEM], noj = 0;
#if CH_CLAW_ORDER
        for (int r = 0; r < CH_NITEM + 2 && noj < T->nitem; r++) for (int j = 0; j < T->nitem; j++) if (T->ci[j].on && T->rank_item[j] == r) oj[noj++] = j;
#else
        for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) oj[noj++] = j;
#endif
        for (int k = 0; k < 2; k++) if (T->claw_on[k] && !T->claw[k].hold) {
            int32_t cs = k == 0 ? 228 : 237; Claw tmp = T->claw[k];
            for (int q = 0; q < noj; q++) { int j = oj[q]; ClawItem v; float d; int ng = 0; ch_view(T, 0, j, &v);
                if (!claw_hit_test(&tmp, cs, &v, &d)) continue;
#if CH_LOS_SOLID
                (void)ng; (void)g;
                if ((CH_LS(), !solid_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, LS.top, LS.ntop, LS.box, LS.nbox, LS.side, LS.nside, (int)T->item[j].serial))) { if (CH_ORD_PAIRS) ch_order_claw_tie(T, &tmp, j, d); claw_hit_set(&tmp, (int32_t)T->item[j].serial, d); } }
#else
                for (int q = 0; q < nf; q++) if (fo[q] != (int32_t)T->item[j].serial) g[ng++] = f[q];
                if (!hit_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, g, ng)) { if (CH_ORD_PAIRS) ch_order_claw_tie(T, &tmp, j, d); claw_hit_set(&tmp, (int32_t)T->item[j].serial, d); } }
#endif
            /* (acc11) the loose coins' sensors, registered in their own updates: after the items and carriers, newest first */
            if (CH_COIN_CLAW) for (int c = T->ncoin - 1; c >= 0; c--) { ClawItem v; float d; if (!T->coin_on[c]) continue; ch_view(T, 2, c, &v);
                if (!claw_hit_test(&tmp, cs, &v, &d)) continue;
#if CH_LOS_SOLID
                if ((CH_LS(), !solid_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, LS.top, LS.ntop, LS.box, LS.nbox, LS.side, LS.nside, -1))) claw_hit_set(&tmp, 600 + c, d); }
#else
                if (!hit_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, f, nf)) claw_hit_set(&tmp, 600 + c, d); }
#endif
            for (int ib = 0; ib < CH_NBOB; ib++) { int i = CH_CLAW_ORDER ? CH_NBOB - 1 - ib : ib; ClawItem v; float d; if (T->bob_on[i] != 1) continue; ch_view(T, 1, i, &v);
#if CH_LOS_SOLID
                if (claw_hit_test(&tmp, cs, &v, &d) && (CH_LS(), !solid_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, LS.top, LS.ntop, LS.box, LS.nbox, LS.side, LS.nside, -1))) claw_hit_set(&tmp, 221 + i, d); }
#else
                if (claw_hit_test(&tmp, cs, &v, &d) && !hit_los_blocked(v.x, v.y + 8.0f, tmp.hx, tmp.hy, f, nf)) claw_hit_set(&tmp, 221 + i, d); }
#endif
            if (tmp.held != T->claw[k].held) { h->cand[k] = tmp.held; h->cand_d[k] = tmp.cand_d; }
        }
#undef CH_LS
    }
}

/* ---------------- one frame ---------------- */
CH_FN uint32_t ch_rider_bit(int kind, int idx) { return kind == 1 ? (1u << idx) : (idx < 27 ? 1u << (5 + idx) : 0u); }
CH_FN void ch_spring_search(Trial *T, int j) {           /* main+0x13b9a50 (item.md): riders standing on the spring's top */
    /* [read 2026-11-15 (mach2), main+0x13b9a50 to the end] the riders are the members of the top's feet rider list, i.e.
       those whose last query linked them (item.h item_feet_link; CH_FEET_LINK); by the rider's kind byte +0x2b8 (Bob-omb
       3; spring, P-switch, carrier, coin 5: all EnemyUber, so the enemy refusals hold for items too: rising with +0x684
       == -1, +0x521 bit 2, +0x524 & 0x10400010; main+0xd83ac0, false here); with the list full (+0x16d0 > 19) nothing;
       a rider already listed goes on to the hold only if its kind is 5 (a Bob-omb is skipped); the hold (vtable +0x1c0)
       unless it is held already (+0x1d0: +0x524 bit 19) */
    Item *sp = &T->item[j]; ChItem *c = &T->ci[j]; int found = 0;
    for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1 && (T->bob[i].on_id == (int)sp->serial || T->bob[i].hit_owner[3] == (int)sp->serial) && !(c->riders >> i & 1)) {   /* (the feet record counts even when the head won the query: cls3d 000000d003 222 on 229 at 2,898) */
        Bob *b = &T->bob[i];
        if (CH_FEET_LINK && !T->bob_link[i]) continue;
        if (!hit_spring_list(1, b->vy, b->f520, b->f524)) continue;   /* (held by another spring: listed, not held again) */
        if (sp->sp_n + found > 19) continue;
        c->riders |= 1ull << i; found++;
        if (!(b->f524 & 0x80000u)) bob_ev_spring_hold(b);
    }
    for (int k = 0; k < T->nitem; k++) if (T->item[k].on_id == (int)sp->serial && k != j && T->ci[k].on) {   /* (tests reordered: speed only) */
        Item *it = &T->item[k]; int listed = (int)(c->riders >> (8 + k) & 1);
        if (CH_FEET_LINK && !it->feet_link) continue;
        if (!hit_spring_list(CH_SPRING_KIND5, it->vy, it->f520, it->f524)) continue;
        if (sp->sp_n + found > 19) continue;
        if (!listed) { c->riders |= 1ull << (8 + k); found++; }
        else if (!CH_SPRING_KIND5) continue;
        if (!(it->f524 & 0x80000u)) { it->f524 |= 0x80000u; it->f658 |= 7u; it->t688 = 30; }
    }
    for (int k = 0; k < T->ncoin; k++) if (T->coin_on[k] && T->coin[k].on_id == (int)sp->serial) {   /* a coin: kind 5 */
        Item *it = &T->coin[k]; int listed = (int)(c->riders >> (48 + k) & 1);
        if (CH_FEET_LINK && !it->feet_link) continue;
        if (!hit_spring_list(1, it->vy, it->f520, it->f524)) continue;
        if (sp->sp_n + found > 19) continue;
        if (!listed) { c->riders |= 1ull << (48 + k); found++; }
        else if (!CH_SPRING_KIND5) continue;
        if (!(it->f524 & 0x80000u)) { it->f524 |= 0x80000u; it->f658 |= 7u; it->t688 = 30; }
    }
    item_spring_press(sp, found);
}
/* a head bump passed down a stack (item.h item_bumps_below / item_stack_bump, main+0x12941e0 -> main+0xd81e60): after
   the bumper's query, if its head hit while it stands on a spring's or P-switch's top or box, that owner's vy > 0
   becomes 0 (its head below the bumper's), and the same on down the chain of feet owners, stopped at one that did not
   rise (its +0x258 < 0 test is not modelled: taken as true) */
/* [read in full 2026-11-15, mach3: main+0xd81e60, and its call in main+0x12941e0] The caller passes the bumper's feet
   owner; the loop, for each owner X down the chain (bound = FLT_MAX at first, then the last owner's head):
   1. stop if X did not rise (y - +0x308 <= 0) AND its +0x258 < 0;
   2. stop unless X's head (y + sensor head) < bound;
   3. vy > 0 -> 0 (an enemy-class X only without +0x524 & 0x4000010: not modelled, never seen);
   4. X's chosen feet record -> its shape's owner (the same shape-kind tests as the caller; carriers end it);
   (X held through +0x338 -> +0x10: the holder's +0x658 |= 0x20000000, stop: not modelled).
   +0x258 is the ride step the tops write into the rider in their update (main+0xe2c870); the frame end of every
   actor zeroes it (+0x254 = +0x258 = 0 after the update), so at the bump it is
   non-zero only when X's feet owner updated after X and before the bumper: then it is that top's y step. The old
   model stopped at every owner that did not rise (0012228046 at 3,365: spring 138 under the ceiling on falling
   P-switch 170, which lands on rising spring 142 this frame; the game's 142 stops: vy 0) */
CH_FN int ch_r258_neg(const Trial *T, const Item *X, int k, int bumper_rank) {
    if (!X->feet_link || X->on_id < 0) return 0;
    int j = ch_item_of_serial(T, X->on_id); if (j >= 0 && T->ci[j].on) {
        const Item *Y = &T->item[j];
        if (!(T->rank_item[j] > T->rank_item[k] && T->rank_item[j] < bumper_rank)) return 0;
        if (X->on_box) return Y->y - T->ci[j].sy < 0.0f;
        return (Y->y - (Y->prof == 48 ? Y->press : 0.0f)) - (T->ci[j].sy - (Y->prof == 48 ? T->ci[j].spress : 0.0f)) < 0.0f;
    }
    for (int c = 0; c < 2; c++) if (T->car_on[c] && X->on_id == (c == 0 ? 258 : 260)) {
        if (!(T->rank_car[c] > T->rank_item[k] && T->rank_car[c] < bumper_rank)) return 0;
        return T->car[c].tr.y - T->car_sy[c] < 0.0f;
    }
    return 0;
}
/* main+0x12941e0, before main+0xd81e60 (read in the decompile, acc9): no bump when the bumper's chosen head record's
   shape belongs to an actor whose own chosen feet record (core+0x880 + 0x38 core[0x3d0], valid, live handle) is on a
   shape of the bumper: what it hit its head on stands on it. 0420381901 at 3,895: P-switch 162 rides spring 181 up,
   its head meets spring 180 (which stands on 162 and updates after it); the game's 181 keeps vy 5.3125. The owner's
   record is the one its latest query left (this frame's if it has updated already) = its on_id */
CH_FN int ch_head_owner_on_me(const Trial *T, const Item *it) {
    int k;
    if (!CH_BUMP_HEADOWN || it->hown <= 0) return 0;
    k = ch_item_of_serial(T, it->hown);
    return k >= 0 && T->ci[k].on && T->item[k].on_id == (int)it->serial;
}
CH_FN void ch_stack_bump(Trial *T, uint64_t f658, int32_t on_id, float head, int bumper_rank) {
    float bound = 3.402823466e+38f;   /* main+0x2318eec */
    (void)head;
    if (!(f658 & 0x1000000u)) return;
    for (int depth = 0; depth < CH_NITEM + 2 && on_id >= 0; depth++) {   /* (acc13 fourth part: the whole pile) */
        int k = -1;
        k = ch_item_of_serial(T, on_id); if (k >= 0 && !T->ci[k].on) k = -1;
        if (k < 0) return;
        {   Item *X = &T->item[k]; float rose = X->y - T->ci[k].sy, xh;
            if (rose <= 0.0f && ch_r258_neg(T, X, k, bumper_rank)) return;
            xh = X->y + item_head_off(X);
            if (!(xh < bound)) return;
            if (X->vy > 0.0f) X->vy = 0.0f;
            bound = xh; on_id = X->on_id; }
    }
}
CH_FN void ch_spring_throw(Trial *T, int j) {            /* the throw after the spring's base update (item.md, step 7) */
    Item *sp = &T->item[j]; ChItem *c = &T->ci[j];
    if (!sp->sp_launch || !c->riders) { if (sp->sp_launch) item_spring_throw(sp); return; }
    for (int i = 0; i < CH_NBOB; i++) if (c->riders >> i & 1) {
        Bob *b = &T->bob[i];
        if (b->y > sp->y) bob_ev_spring_launch(b); else bob_ev_spring_release(b);
    }
    /* an item rider [read 2026-11-15, mach3: main+0x13b8eb8..]: the spring's own vy (5.5, or 2.75 under a ceiling) is
       written only for a rider whose kind byte +0x2b8 is 0 or 4; springs, P-switches and coins are kind 5, so for them
       only the rider's vtable call: +0x1c8 = main+0x128c950 if its y is above the spring's (only while held, +0x524 bit
       19: vy = *(+0x3f0)+0xd10 (5.5 for an item; +0xd30 with +0x520 bit 25, not seen), bits 19 / 20 cleared, +0x528 |=
       0x4000, +0x658 &= ~0x1cf, +0x660 |= 7, +0xcfc |= 0x200000), else +0x1d8 = main+0x128c9d0 (always: bits 19 / 20
       and +0x658 & 0x1cf cleared; vy untouched). Was: vy = 5.5 for every held item rider, also one let go (0000024018
       136 at 3,581: on 229 beside 116 at 116's height when 116 launched) */
    for (int k = 0; k < T->nitem; k++) if (c->riders >> (8 + k) & 1) {
        Item *it = &T->item[k];
        if (it->y > sp->y) { if (it->f524 & 0x80000u) { it->f524 &= 0xffe7ffffu; it->f528 |= 0x4000u; it->f658 &= 0xfffffffffffffe30ull; it->f660 |= 7u; it->vy = 5.5f; it->cfc21 = 1; } }   /* (acc17) +0xcfc bit 21: item.h ITEM_LAUNCH_KEEP */
        else { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; }
    }
    for (int k = 0; k < T->ncoin; k++) if (c->riders >> (48 + k) & 1) {   /* an enemy rider: +0x1c8 above the spring, else +0x1d8 */
        Item *it = &T->coin[k];
        if (it->y > sp->y) item_coin_spring_launch(it); else { it->f524 &= 0xffe7ffffu; it->f658 &= 0xfffffffffffffe30ull; }
    }
    c->riders = 0;
    item_spring_throw(sp);
}
/* crush.md's test with an actor's own box (the crush object's box *(*(obj+0x10)+0x248): bottom, top, half-width):
   Bob-omb 3 / 8 / 7.9 (cr_hit), spring 5 / 9 / 8, P-switch 5 / 8 / 8 (dumps runs/heapflip, mach2ps_trace) */
#ifndef CH_CRUSH_SEG
#define CH_CRUSH_SEG 2   /* acc6: 2 = the query as read (ch_crush_seg2: coins, actors' shapes and tiles, nearest record); 1 = acc5's
                            coins-only closed intervals; 0 = tile floors (cr_hit / ch_crush_box) */
#endif
/* [G, read 2026-11-16 (acc5): main+0x1290e30 at 0x129208c..0x12920d0 passes +0x254 (this frame's ride x) to
   main+0xd853f0; main+0xd85830 builds the segment; the query is vtable +0x180 = main+0x1077c40 -> main+0x107a850 with
   face mask 1 (the course segment test main+0xe2d2e0)]: A = (2 + (x - hw), y + bot), B = ((x + hw) - 2, y + bot), then
   rebuilt round its middle from its length and the ground's angle (0 here: cos 1, sin 0); with the ride x < 0 and the
   course's version level (*(main+0x2a692f8)+0x28 = 5 in the heap dump) > 3 both ends move by -ride x. Each height
   tests every coin tile as closed intervals (A inside, main+0xe312c0, bounds inclusive; or the left face, mask 1,
   crossed: a gap of 0.002 is not a hit, 0000e80101 Bob-omb 225); a hit of kind 8 (a coin while the switch is on)
   crushes. So a segment that starts exactly on a coin's right edge (a Bob-omb at x 101.9: A.x = 96.0) is crushed,
   which cr_hit's tile floors missed (0000900003 Bob-omb 225 at 4,931 and 21 more of the benchmarks). 0204000008 Bob-omb
   221 at (69.9, 1406.999) IS crushed in the game (acc6: runs/acc5c_trace, state 4 at 4,931; the benchmark's record of
   it had stopped at 2,586). Superseded by ch_crush_seg2 (CH_CRUSH_SEG 2), which is this plus the rest of the query. */
CH_FN int ch_crush_seg(float x, float y, float rx, uint32_t coins, float bot, float top, float hw) {
    const signed char CT[CR_NCOIN][2] = CR_COIN_TILES;
    float ax = 2.0f + (x - hw), bx = (x + hw) - 2.0f, h = y + bot, end = y + top, mx, len, half;
    mx = (ax + bx) * 0.5f;
    { float u = ax - bx, v = h - h; u = u * u; v = v * v; len = sqrtf(u + v); }
    half = (len * 1.0f) * 0.5f;
    ax = mx - half; bx = half + mx;
    if (bx < ax) { float q = ax; ax = bx; bx = q; }
    if (rx < 0.0f) { ax = ax - rx; bx = bx - rx; }
    for (;;) {
        for (int q = 0; q < CR_NCOIN; q++) if (coins >> q & 1) {
            float L = (float)(CT[q][0] * 16), B = (float)(CT[q][1] * 16);
            if (B <= h && h <= B + 16.0f && L <= bx && ax <= L + 16.0f) return 1;   /* (closed intervals; see above) */
        }
        if (h >= end) return 0;
        h = h + 8.0f < end ? h + 8.0f : end;
    }
}
/* acc6 (read in full: main+0xd853f0, 0xd85830, 0x1077c40 (a thunk to 0x107a850), 0x107a850, 0x107aa80, 0xe2d2e0,
   0xe2d600, 0xe2d920, 0xe2d150, 0xe2e2c0, 0xe312c0; crush.md "The query"): the crush object's query is main+0xe2d2e0
   with mask 1 over tiles AND actors' shapes; a height crushes when the nearest record (least squared distance from A)
   is of kind 8 or 0x2b, any other nearest record sends the test to the next height. Only the grid cells
   floor((min - 0.001) / 16) .. floor(max / 16) are visited (so 0000e80101 Bob-omb 225, B.x 287.998, never meets coin
   (18, 86) at 288). A inside a box (closed) is a hit at A; on a face (within 1e-5) the faces are tried first.
   Not read: the order of a cell's list (a tie at equal distance between an A-inside record of a coin and of an actor's
   box goes to the one visited last): such a tie sets CH_GU_CRUSHQ (one trial in the three benchmarks, 0660240121).
   The actors' shapes are tested whenever the segment meets them (the cells they register in: not read). */
#ifdef CH_CQ_STAT
static long cq_stat[8];
#endif
/* e2e2c0 for a box (L, B, R, T) against A = (ax, h) -> B = (bx, h), mask 1 (the left face only): 1 and *d (the squared
   distance of the record from A) on a hit */
CH_FN int ch_cq_box_k(float ax, float bx, float h, float L, float B, float R, float Tp, float ox, float oy, float *d, int *kind);
CH_FN int ch_cq_box(float ax, float bx, float h, float L, float B, float R, float Tp, float ox, float oy, float *d) { int k; return ch_cq_box_k(ax, bx, h, L, B, R, Tp, ox, oy, d, &k); }
/* (acc17) *kind: 0 the record of a start inside the box, 1 of a crossing of its left face (for ch_crush_tie) */
CH_FN int ch_cq_box_k(float ax, float bx, float h, float L, float B, float R, float Tp, float ox, float oy, float *d, int *kind) {
    const float E = 9.99999975e-06f, EN = -9.99999975e-06f;
    int inside = 1, on = 0;
    *kind = 0;
    { float f = L - ax; if (0.0f < f) inside = 0; else if (f <= E && EN <= f) on = 1; }
    { float f = R - ax; if (f < 0.0f) inside = 0; else if (f <= E && EN <= f) on = 1; }
    { float f = B - h; if (0.0f < f) inside = 0; else if (f <= E && EN <= f) on = 1; }
    { float f = Tp - h; if (f < 0.0f) inside = 0; else if (f <= E && EN <= f) on = 1; }
    if (inside && !on) { *d = 0.0f; return 1; }
    {   float a0 = ax - ox, a1 = h - oy, b0 = bx - ox, b1 = h - oy, l = L - ox, bb = B - oy, t = Tp - oy;
        { float u = a0 - b0, v = a1 - b1; u = u * u; v = v * v; u = u + v; if (u <= E && EN <= u) return 0; }
        if (solid_seg_hit(a0, a1, b0, b1, l, bb, l, t)) {
            float sv, P[4] = { a0, a1, b0, b1 }, Q[4] = { l, bb, l, t };
            (void)solid_seg_seg(P, Q, &sv, 0);
            { float hx = a0 + sv * (b0 - a0), hy = a1 + sv * (b1 - a1), px = ox + hx, py = oy + hy, u = ax - px, v = h - py; u = u * u; v = v * v; *d = u + v; }
            *kind = 1; return 1;
        }
    }
    if (inside) { *d = 0.0f; return 1; }
    return 0;
}
CH_FN int ch_cq_cells(float lo, float hi, float c0, float c1) {   /* main+0xe2d2e0's cell range on one axis meets [c0, c1) */
    int a = cr_floor16(lo + -0.001f), b = cr_floor16(hi), k0 = cr_floor16(c0), k1 = cr_floor16(c1) - (cr_floor16(c1) * 16 == (int)c1 && c1 > c0);
    return a <= k1 && k0 <= b;
}
/* (acc17) CH_CRUSHQ_TIE [G, read: main+0xe2d2e0's cell walk (x cells ascending, y inside), main+0xe2d600 (each cell's
   list from its head, every listed shape tested in every cell that lists it) and main+0xe2d920's end (decomp303
   00e2d920.c l. 117-153)]: a hit farther than the best so far is dropped; one nearer by more than 1.1920929e-07 (squared)
   replaces it; one within that replaces it too unless its angle term (|segment angle - 0x40000000 - the record's angle|)
   is below the kept one's, and the kept term starts at 0 and is only written by such a tie: so of records at one
   distance and of one kind (the same angle) the LAST VISITED stays. A cell's list holds the course's tiles (the coins)
   before the actors' shapes, so a coin tied with an actor's box loses whenever that box is listed in the coin's cell or
   a later one. The model refused these trials (CH_GU_CRUSHQ, about 0.3% of trials, at the flip). Seen and dumped:
   03cf342100@100 at 4,931 (runs/acc17d13_trace): spring 143 at x 376, its segment starts at 370.0 inside coin (23, 86)
   and inside P-switch 170's box (354.5 .. 370.5): the game does not crush it (it is pushed up onto the block), while 170
   is crushed. Returns 1 the coin stays the answer, 0 another shape is, -1 not decided (records of different kinds, or
   two statics: refused as before). m: the smallest squared distance. */
#ifndef CH_CRUSHQ_TIE
#define CH_CRUSHQ_TIE 1
#endif
CH_FN int ch_crush_tie(const Trial *T, const ChShapes *S, int skip_id, float ax, float bx, float h, float m) {
    const signed char CT[CR_NCOIN][2] = CR_COIN_TILES;
    int ca = cr_floor16(ax + -0.001f), cb = cr_floor16(bx), ra = cr_floor16(h + -0.001f), rb = cr_floor16(h);
    int ckey = -1, okey = -1, ckind = -1, okind = -1, mixed = 0; float d; int k;
#define CH_TIED(D) (!(1.1920929e-07f < (D) - m || (D) - m < -1.1920929e-07f))
#define CH_KEY(CX, CY) ((((CX) < cb ? (CX) : cb) - ca) * 4 + (((CY) < rb ? (CY) : rb) - ra))   /* the last walked cell that lists it */
    if (!CH_CRUSHQ_TIE) return -1;
    for (int q = 0; q < CR_NCOIN; q++) if ((T->coins >> q & 1) && T->t < CH_UNFLIP) {
        float L = (float)(CT[q][0] * 16), B = (float)(CT[q][1] * 16);
        if (!ch_cq_cells(ax, bx, L, L + 16.0f) || !ch_cq_cells(h, h, B, B + 16.0f)) continue;
        if (ch_cq_box_k(ax, bx, h, L, B, L + 16.0f, B + 16.0f, L, B, &d, &k) && CH_TIED(d)) {
            int key = CH_KEY(CT[q][0], CT[q][1]) * 2; if (key > ckey) ckey = key; if (ckind >= 0 && ckind != k) mixed = 1; ckind = k; } }
    for (int i = 0; i < S->nbox; i++) { const SolidBox *q = &S->box[i]; int h4[4];
        if (q->id >= 9000 || q->id == skip_id) continue;
        if (ch_cq_box_k(ax, bx, h, q->L, q->B, q->R, q->T, q->L + 8.0f, q->B, &d, &k) && CH_TIED(d)) {
            int key; solid_box_cells4(q, h4); key = CH_KEY(h4[1], h4[3]) * 2 + 1; if (key > okey) okey = key; if (okind >= 0 && okind != k) mixed = 1; okind = k; } }
    /* (a carrier's side or a static shape tied with the coin: not decided here) */
    for (int i = 0; i < S->nside; i++) { const SolidSide *q = &S->side[i];
        if (q->dir != 0 || q->id == skip_id) continue;
        if (solid_los_poly(ax, h, bx, h, q->x + q->ox, q->y + q->oy, q->fx, q->fy0, q->fx, q->fy1, 1, 1)) {
            float o0 = q->x + q->ox, o1 = q->y + q->oy, a0 = ax - o0, a1 = h - o1, b0 = bx - o0, b1 = h - o1, sv, P[4] = { a0, a1, b0, b1 }, Q[4] = { q->fx, q->fy0, q->fx, q->fy1 };
            (void)solid_seg_seg(P, Q, &sv, 0);
            { float hx = a0 + sv * (b0 - a0), hy = a1 + sv * (b1 - a1), u = ax - (o0 + hx), v = h - (o1 + hy); u = u * u; v = v * v; d = u + v; }
            if (CH_TIED(d)) return -1; } }
    for (int i = 0; i < SOLID_NSTATIC; i++) { const SolidStatic *q = &solid_static[i];
        if (solid_static_coin[i]) continue;
        if (!(q->att >> 20 & 7u) || (q->att & 0xffu) == 0xeu) continue;
        if (!ch_cq_cells(ax, bx, q->L, q->R) || !ch_cq_cells(h, h, q->B, q->T)) continue;
        if ((q->att & 0xffu) == 0x2bu) continue;
        if (q->poly) { if (!(q->mask & 1)) continue; if (solid_los_poly(ax, h, bx, h, q->ox, q->oy, q->x0, q->y0, q->x1, q->y1, q->mask, 1)) return -1; }
        else if (ch_cq_box_k(ax, bx, h, q->L, q->B, q->R, q->T, q->L, q->B, &d, &k) && CH_TIED(d)) return -1;
    }
#undef CH_TIED
#undef CH_KEY
    if (ckey < 0 || okey < 0 || mixed || ckind != okind) return -1;
    return ckey > okey;
}
/* one height of the crush test: 1 crush, 0 not; *amb set when the answer rests on a shape whose grid cells or tie
   order is not read (actors' shapes) */
CH_FN int ch_crush_q(const Trial *T, const ChShapes *S, int skip_id, float ax, float bx, float h, int *amb) {
    const signed char CT[CR_NCOIN][2] = CR_COIN_TILES;
    float bd = 3.4028235e+38f, cd = 3.4028235e+38f, d; int any = 0, coin = 0;
    for (int q = 0; q < CR_NCOIN; q++) if ((T->coins >> q & 1) && T->t < CH_UNFLIP) {   /* (acc13: coins again from CH_UNFLIP) */
        float L = (float)(CT[q][0] * 16), B = (float)(CT[q][1] * 16);
        if (!ch_cq_cells(ax, bx, L, L + 16.0f) || !ch_cq_cells(h, h, B, B + 16.0f)) continue;
        if (ch_cq_box(ax, bx, h, L, B, L + 16.0f, B + 16.0f, L, B, &d) && d < cd) cd = d;
    }
    if (cd < 3.4028235e+38f) { coin = 1; bd = cd; }
    /* the others (not kind 8 or 0x2b): P-switch boxes, carriers' left sides, static tiles and walls */
    {   float od = 3.4028235e+38f;
        for (int i = 0; i < S->nbox; i++) { const SolidBox *q = &S->box[i];
            if (q->id >= 9000 || q->id == skip_id) continue;
            if (ch_cq_box(ax, bx, h, q->L, q->B, q->R, q->T, q->L + 8.0f, q->B, &d) && d < od) od = d; }
        for (int i = 0; i < S->nside; i++) { const SolidSide *q = &S->side[i];
            if (q->dir != 0 || q->id == skip_id) continue;
            if (solid_los_poly(ax, h, bx, h, q->x + q->ox, q->y + q->oy, q->fx, q->fy0, q->fx, q->fy1, 1, 1)) {
                float o0 = q->x + q->ox, o1 = q->y + q->oy, a0 = ax - o0, a1 = h - o1, b0 = bx - o0, b1 = h - o1, sv, P[4] = { a0, a1, b0, b1 }, Q[4] = { q->fx, q->fy0, q->fx, q->fy1 };
                (void)solid_seg_seg(P, Q, &sv, 0);
                { float hx = a0 + sv * (b0 - a0), hy = a1 + sv * (b1 - a1), u = ax - (o0 + hx), v = h - (o1 + hy); u = u * u; v = v * v; d = u + v; }
                if (d < od) od = d; } }
        for (int i = 0; i < SOLID_NSTATIC; i++) { const SolidStatic *q = &solid_static[i];
            if (solid_static_coin[i]) continue;   /* (the coins: above) */
            if (!(q->att >> 20 & 7u) || (q->att & 0xffu) == 0xeu) continue;
            if (!ch_cq_cells(ax, bx, q->L, q->R) || !ch_cq_cells(h, h, q->B, q->T)) continue;
            if ((q->att & 0xffu) == 0x2bu) { if ((T->coins & 0x80000000u)) continue; if (!q->poly && ch_cq_box(ax, bx, h, q->L, q->B, q->R, q->T, q->L, q->B, &d) && d < bd) { bd = d; coin = 1; } continue; }   /* (a P-block: crushes as a coin; (acc13) open while the switch is on, CH_PBLOCK: reached at CH_UNFLIP) */
            if (q->poly) { if (!(q->mask & 1)) continue;
                if (solid_los_poly(ax, h, bx, h, q->ox, q->oy, q->x0, q->y0, q->x1, q->y1, q->mask, 1)) {
                    float a0 = ax - q->ox, a1 = h - q->oy, b0 = bx - q->ox, b1 = h - q->oy, sv, P[4] = { a0, a1, b0, b1 }, Q[4] = { q->x0, q->y0, q->x1, q->y1 };
                    (void)solid_seg_seg(P, Q, &sv, 0);
                    { float hx = a0 + sv * (b0 - a0), hy = a1 + sv * (b1 - a1), u = ax - (q->ox + hx), v = h - (q->oy + hy); u = u * u; v = v * v; d = u + v; }
                    if (d < od) od = d; } }
            else if (ch_cq_box(ax, bx, h, q->L, q->B, q->R, q->T, q->L, q->B, &d) && d < od) od = d;
        }
        if (od < 3.4028235e+38f) {
            any = 1;
            if (coin) { float df = od - bd; if (!(1.1920929e-07f < df || df < -1.1920929e-07f)) {
                int w = ch_crush_tie(T, S, skip_id, ax, bx, h, od < bd ? od : bd);   /* (acc17) CH_CRUSHQ_TIE */
                if (w < 0) *amb = 1; else if (w == 0) coin = 0;
#ifdef CH_CQ_STAT
                cq_stat[2]++;
#endif
                } else if (od < bd) { coin = 0;
#ifdef CH_CQ_STAT
                cq_stat[1]++;
#endif
                } }
#ifdef CH_CQ_STAT
            cq_stat[3]++;
#endif
        }
    }
    (void)any;
    return coin;
}
CH_FN int ch_crush_seg2(Trial *T, const ChShapes *S, int skip_id, float x, float y, float rx, float bot, float top, float hw) {
    float ax = 2.0f + (x - hw), bx = (x + hw) - 2.0f, h = y + bot, end = y + top, mx, len, half; int amb = 0;
    mx = (ax + bx) * 0.5f;
    { float u = ax - bx, v = h - h; u = u * u; v = v * v; len = sqrtf(u + v); }
    half = (len * 1.0f) * 0.5f;
    ax = mx - half; bx = half + mx;
    if (bx < ax) { float q = ax; ax = bx; bx = q; }
    if (rx < 0.0f) { ax = ax - rx; bx = bx - rx; }
    for (;;) {
        int r = ch_crush_q(T, S, skip_id, ax, bx, h, &amb);
        if (amb) { T->gave |= CH_GU_CRUSHQ; if (!T->gave_t) T->gave_t = T->t; }
        if (r) return 1;
        if (h >= end) return 0;
        h = h + 8.0f < end ? h + 8.0f : end;
    }
}
CH_FN int ch_crush_box(float x, float y, uint32_t coins, float bot, float top, float hw) {
    float x0 = 2.0f + (x - hw), x1 = (x + hw) - 2.0f, h = y + bot, end = y + top;
    for (;;) {
        int ty = cr_floor16(h);
        for (int tx = cr_floor16(x0); tx <= cr_floor16(x1); tx++) { int c = cr_coin_at(tx, ty); if (c >= 0 && (coins >> c & 1)) return 1; }
        if (h >= end) return 0;
        h = h + 8.0f < end ? h + 8.0f : end;
    }
}
/* SA: the frame's one list of every item's and carrier's shapes, item j's own included (solid.h skips them:
   SOLID_SKIP_SELF), or 0: the list without item j is built here (speed only; the results are the same) */
/* (acc10) A blast after the flip breaks the coin blocks it reaches (read 2026-11-16: main+0xe22210 -> main+0xe258d0, the
   block kinds 7..9, which a coin tile answers while the P-switch is on (0x08100008); main+0xe4f830 makes the block actor,
   profile 43, with the spawn word 0x620121: bit 0 a hit, bit 8 break (the block init's first state is Break, 3), the
   bound mode +0x4bc = 2 (from below); the tile leaves the map at once). Break (enter main+0x138a7a0, execute 0x138aec0):
   four frames to live (+0x4b8 4 in the frame it is made, 3, 2, 1, 0 and
   the delete request +0x52 in the block's own update of the fifth frame; dumps runs/acc10a_trace, 0c04100000), its
   collider stops nothing (P-switch 152 falls through it) but still reports touches. The block's touch main+0x138cec0
   (its collider's feet callback +0x378 = main+0x138ceb0, from the query's first touch list at the sweep's end,
   main+0xe24630): nothing once the block is gone (+0x52); a feet touch needs the toucher's actor +0x234 at least 6 above
   the block's +0x234 (version level 5 > 0); then, the bound mode being 2 (up), the bump attack main+0x138dc50 (the
   sensor's +0x398 bit 2 clear for every chamber sensor; spawn word +0x55 bit 1 clear): unless the actor is gone, has
   +0x2a0 or its counter +0x2bc is still running, +0x2bc = 8. The actor's next frame calc main+0x8d7c70 finds 8, writes
   7 and calls its vtable +0x140: for springs and P-switches main+0x135a960 (item.h item_bump_hit: vy 3); for the
   Bob-omb and the coin main+0x128c510, the hit request with attack 10 (the Bob-omb's Down state with its fuse: not
   ported: the model runs on without it, or refuses the trial with CH_BRK_GIVEUP 1, CH_GU_BUMP). So a touch counts in the frame the blast is made (actors after the dying Bob-omb) and the three
   frames after; the counter here is lowered at the block actors' place in the frame (after the claws, before the
   items: the update list is by profile, and only profiles 48..74 are sorted by y: item.md "Update order"; a block made
   in a frame is not in that frame's list). The touch test is the
   feet's cast of the final vertical pass (the first pass registers no touch: core+0x180 bit 0, main+0xe2e770 l. 94),
   from (px, py + 0.02) to (the x the sides left, the moved y), as main+0xe32260 tests a box (inclusive,
   widened by the feet's half width): main+0xe2e770 registers the touch whether or not it keeps a record. */
#ifndef CH_BRK
#define CH_BRK 1
#endif
#define CH_GU_BUMP     1024u        /* (CH_BRK_GIVEUP only) a Bob-omb or a loose coin bumped by a breaking block (attack 10: not ported) */
#ifndef CH_BRK_GIVEUP
#define CH_BRK_GIVEUP 0   /* (acc10) 0: a bumped Bob-omb or coin is run on without the bump (its vy 3, knock and Down state are
                             not ported; in the 5,000 set 111 trials have one, 108 of them exact without it: refusing them
                             cost the search 2.2% of the trials for 3 mismatches); 1: refuse the trial (CH_GU_BUMP) */
#endif
CH_FN int ch_brk_touch(const Trial *T, float sx, float sy, float ex, float ey, float foot_w, float half_w, float ay) {
    const signed char CT[CR_NCOIN][2] = CR_COIN_TILES;
    if (!T->brk) return 0;
    for (int q = 0; q < CR_NCOIN; q++) if (T->brk >> (4 * q) & 0xfull) {
        SolidBox nb; float hx, hy;
        nb.L = (float)(CT[q][0] * 16); nb.R = nb.L + 16.0f; nb.B = (float)(CT[q][1] * 16); nb.T = nb.B + 16.0f;
        if (!(ay - nb.B >= 6.0f)) continue;   /* (main+0x138cec0: actor +0x234 - block +0x234 < 6 refused) */
        nb.pL = nb.L; nb.pB = nb.B; nb.pR = nb.R; nb.pT = nb.T; nb.id = 0; nb.crush = 0; nb.odx = nb.ody = 0.0f; nb.owner_on = 0; nb.upd = 0; nb.pupd = 0; nb.hdec = 0;
        if (solid_box_ray2_w(&nb, 3, foot_w, half_w, sx, sy, ex, ey, &hx, &hy)) return q + 1;   /* (acc12: which block) */
    }
    return 0;
}
CH_FN void ch_brk_frame(Trial *T) {   /* the block actors' updates: one frame less to live */
    uint64_t b = T->brk;
    for (int q = 0; q < CR_NCOIN; q++) if (b >> (4 * q) & 0xfull) b -= 1ull << (4 * q);
    T->brk = b;
}
CH_FN void ch_item_update_s(Trial *T, int j, const ChTiles *TL, const ChShapes *SA) {
    Item *it = &T->item[j]; ChItem *c = &T->ci[j]; ChShapes LS_; const ChShapes *Sp = SA; float px = c->sx, py = c->sy;
    float ox = it->x, oy = it->y;
    (void)ox; (void)oy;
    c->upd_done = 1;
    if (it->prof == 48) ch_spring_search(T, j);
    if (!SA) { ch_shapes(T, &LS_, j); Sp = &LS_; }
#define S (*Sp)
    /* +0x304/+0x308: its place at the end of its last update; a claw may have moved it since (item_step_at) */
    {
        float cx = 0.0f, cy = 0.0f; int changed;
        /* the ride (as item.h's item_step_at): solid.h's solid_ride (the top's or the box's top face's ride of the
           rider's last feet hit point; none from a pushed-through record), only while the last query linked it into
           that shape's feet rider list (item.h item_feet_link) */
        /* (acc9) which of the owner's shape updates rides it: main+0xe2c2f0 / 0xe2c870 run in the owner's update over the
           riders its list holds, and a rider is in the list from its query on (solid.md "Riding": the ride at frame t is
           what the shapes' updates added since the rider's query of frame t - 1); one shape update takes it and the next
           does not (000300d285 P-switch 170 at 3,923: spring 238 updated after 170 in 3,922 and before it in 3,923; the
           game's 170 gets 238's 3,922 step, 5.125, and not its 3,923 step). So for an item owner: its update of the last
           frame if that came after the rider's (its step from the frame before last's end to the last frame's end), else
           its update of this frame if done, else nothing. Carriers and claw-held owners: as before */
        if (it->feet_link || !CH_FEET_LINK) {
            int k = CH_RIDE_ORDER && it->on_id >= 0 ? ch_item_of_serial(T, it->on_id) : -1;
            if (k >= 0 && k != j && T->ci[k].on && !T->ci[k].carried) {
                const ChItem *ck = &T->ci[k]; const Item *ow = &T->item[k];
                if (ck->prank > c->prank) {
                    if (!ck->upd_done) solid_ride(S.top, S.ntop, S.box, S.nbox, it->on_id, it->on_box, it->on_pt, it->gx, it->gy, &cx, &cy);
                    else if (!it->on_box) { SolidTop o; o.x = ck->sx; o.y = ck->sy; o.px = ck->psx; o.py = ck->psy; o.ox = o.pox = 0.0f;
                        o.sx0 = o.psx0 = -8.0f; o.sx1 = o.psx1 = 8.0f;
                        if (ow->prof == 48) { o.sy = o.psy = 13.5f; o.oy = -ck->spress; o.poy = -ck->pspress; } else { o.sy = o.psy = 0.0f; o.oy = o.poy = 16.0f; }
                        solid_top_ride(&o, it->gx, it->gy, &cx, &cy); }
                    else if (!it->on_pt) { SolidBox o; o.L = ck->sx - 8.0f; o.B = ck->sy; o.R = ck->sx + 8.0f; o.T = ck->sy + 16.0f;
                        o.pL = ck->psx - 8.0f; o.pB = ck->psy; o.pR = ck->psx + 8.0f; o.pT = ck->psy + 16.0f; solid_box_ride(&o, it->gx, it->gy, &cx, &cy); }
                } else if (ck->upd_done) solid_ride(S.top, S.ntop, S.box, S.nbox, it->on_id, it->on_box, it->on_pt, it->gx, it->gy, &cx, &cy);
            } else solid_ride(S.top, S.ntop, S.box, S.nbox, it->on_id, it->on_box, it->on_pt, it->gx, it->gy, &cx, &cy);
        }
#ifdef CH_DEBUG_RIDE
        CH_DEBUG_RIDE(T, it, &S, cx, cy);
#endif
        (void)changed;
        item_step_pre(it, cx, cy);
        /* the switch frame: springs and P-switches are enemy-base actors with the same crush object as the Bob-omb
           (main+0xd853f0 in main+0x1290e30, after the move, before the query): a coin turned solid crushes them too
           (state 4, no explosion, not counted); a crushed item carries nobody (its shapes are gone for the rest of
           the frame). Seen: 0988000000 P-switch 156 crushed at 4,931 in its own update, before Bob-omb 224 standing
           on it, which then gets no ride (+0x674 = 0) */
        if (CH_ITEM_CRUSH && (T->t == CH_FLIP || (CH_PBLOCK && T->t == CH_UNFLIP)) && !(it->f520 & 0x400u) && !(it->f524 & 0x2400010u) && it->state != 7 && it->state != 11 && it->state != 13 && it->state != 14
            && (CH_ITEM_CRUSH_SPRING || it->prof == 49) && (CH_CRUSH_SEG == 2 ? ch_crush_seg2(T, Sp, (int)it->serial, it->x, it->y, cx, 5.0f, it->prof == 48 ? 9.0f : 8.0f, 8.0f) : CH_CRUSH_SEG ? ch_crush_seg(it->x, it->y, cx, T->coins, 5.0f, it->prof == 48 ? 9.0f : 8.0f, 8.0f) : ch_crush_box(it->x, it->y, T->coins, 5.0f, it->prof == 48 ? 9.0f : 8.0f, 8.0f))) {
            /* a spring's update, after its base update, lets its riders go and empties its list when +0x521 bit 2 is
               set (the death sets it; item.md, main+0x13b8430): vtable +0x1d8 = main+0x128c9d0 for each. Seen:
               00c0002400 Bob-omb 221 held by spring 238 walks again at 4,931 (+0x524 bit 19 cleared) */
            if (it->prof == 48 && CH_SPRING_RELEASE && it->sp_launch && c->riders) { ch_spring_throw(T, j); c->riders = 0; }   /* the launch flag: thrown as usual (020000002d 222 at 4,931: vy 5.5) */
            else if (it->prof == 48 && CH_SPRING_RELEASE) {
                for (int i = 0; i < CH_NBOB; i++) if ((c->riders >> i & 1) && T->bob_on[i] == 1) bob_ev_spring_release(&T->bob[i]);
                for (int k = 0; k < T->nitem; k++) if (c->riders >> (8 + k) & 1) { T->item[k].f524 &= 0xffe7ffffu; T->item[k].f658 &= 0xfffffffffffffe30ull; }
                for (int k = 0; k < T->ncoin; k++) if (c->riders >> (48 + k) & 1) { T->coin[k].f524 &= 0xffe7ffffu; T->coin[k].f658 &= 0xfffffffffffffe30ull; }
                c->riders = 0;
            }
            c->on = 0; c->dead = (uint16_t)T->t; return; }
        it->onme_n = 0;   /* who stands on it now (their current feet records): main+0x1079e20's head exception (item.h) */
        for (int k = 0; k < T->nitem; k++) if (T->item[k].on_id == (int)it->serial && k != j && T->ci[k].on && it->onme_n < 4) it->onme[it->onme_n++] = (int)T->item[k].serial;   /* (tests reordered: speed only) */
        for (int k = 0; k < CH_NBOB; k++) if (T->bob_on[k] == 1 && T->bob[k].on_id == (int)it->serial && it->onme_n < 4) it->onme[it->onme_n++] = 221 + k;
        for (int k = 0; k < T->ncoin; k++) if (T->coin_on[k] && T->coin[k].on_id == (int)it->serial && it->onme_n < 4) it->onme[it->onme_n++] = (int)T->coin[k].serial;
        {   int stl = (int)((it->f658 >> 38) & 1u); float qy = stl ? py : it->y;
        item_collide(it, px, py, &TL->T, S.top, S.ntop, S.box, S.nbox, S.side, S.nside, &T->blocks, T->t, ch_rider_bit(0, j));
            /* (acc10) a breaking coin block touched by the feet: the bump attack (ch_brk_touch; +0x2a0 taken as 0) */
            if (CH_BRK && T->brk && it->t2bc == 0 && ch_brk_touch(T, px, py + 0.02f, it->x, qy, 4.0f, 8.0f, qy)) it->t2bc = 8; }
        if (j >= 27 && it->feet_last && it->y == BOB_FLOOR_Y) T->gave |= CH_GU_RIDERBIT;
        /* the carrier's "do not throw" list: a spring whose feet meet a carrier's top (hit.h, main+0x13db390) */
        if (hit_slots_listed(it->prof, 5)) for (int k = 0; k < 2; k++) if (T->car_on[k]) {
            int hit = 0;
#if CH_LIST_TOUCH
            /* every feet cast's hit on the carrier's top line, chosen or not (main+0xe2b3c0 -> main+0xe26fa0: the first
               touch list; main+0xe1cd80's end -> main+0xe24630 -> the top's +0x378 = main+0x13db390) (mach4) */
            for (int q = 0; q < S.ntop && q < 64; q++) if (((q < 32 ? it->ftop_lo >> q : it->ftop_hi >> (q - 32)) & 1) && S.top[q].id == (k == 0 ? 258 : 260)) hit = 1;   /* (the bit first: speed only) */
#else
            hit = it->on_id == (k == 0 ? 258 : 260);
#endif
            if (hit) hit_slots_touch(&T->slots[k], (int)it->serial); }
    }
    /* the caller main+0x12941e0 bumps only when the bumper's vtable +0x348 says so: main+0x135abc0 for springs and
       P-switches = its +0x6e8 object's +0x20 (main+0x1380320: mode +0x148 == 0, so a spring always, a P-switch only
       while its box is on) or its collision object's byte +0x1034 == 0x24 (taken as the chosen feet shape's kind:
       a spring's top '$'; seen, 0012228046 at 3,402: P-switch 170, box off, on spring 142 under the ceiling bumps);
       a Bob-omb's (main+0x1077ef0) is false (no +0x6e8 object) [read 2026-11-15, mach3]. 15a0000008 at 3,510: thrown
       P-switch 152 (box off) on P-switch 162's top under the ceiling: the game's 162 keeps rising */
    it->cfc21 = 0;   /* (acc17) main+0x128b250 at the update's end: +0xcfc &= 0x2e47f7b9 (bit 21 cleared) */
    if ((CH_BUMP_348 == 0 || it->prof == 48 || it->box_mode == 0 || (!it->on_box && ch_on_springy(T, it))) && !ch_head_owner_on_me(T, it)) ch_stack_bump(T, it->f658, it->on_id, it->y + item_head_off(it), T->rank_item[j]);
    if (it->prof == 48) ch_spring_throw(T, j);
    /* +0x17ac is written at the end of the spring's own update (main+0x13b8430, after the base update and the throw),
       from +0x658 as it is then; actors updating later in the frame may still change +0x658 (a spring's release of a
       held rider), so the hit phase reads the value kept here, not +0x658 at the frame's end (acc9: 0200281907 at
       4,442, springs 229 and 124 side by side, 229 let go by spring 112 after its own update) */
    if (it->prof == 48) c->a17ac = (uint8_t)((it->f658 & 1u) && !(it->feet_last && ch_on_springy(T, it)));
    if (it->gap) T->gave |= CH_GU_PART;
    if (it->prof == 49) {
        if (it->box_mode == 0 || (CH_HELD_BOX && c->carried)) { float nb[4]; nb[0] = it->x - 8.0f; nb[1] = it->y; nb[2] = it->x + 8.0f; nb[3] = it->y + 16.0f;
            /* the box's previous place is its owner's place at its previous update (+0x304 then), registered or not
               (box +0x298 -> actor+0x196c; solid.md "Ride round" item 3, checked there on six cls610 dumps) */
            float pb[4]; pb[0] = px - 8.0f; pb[1] = py; pb[2] = px + 8.0f; pb[3] = py + 16.0f;
            for (int q = 0; q < 4; q++) { c->boxp[q] = CH_BOXPREV_PLACE ? pb[q] : c->breg ? c->box[q] : nb[q]; c->box[q] = nb[q]; } c->breg = 1; }
        else c->breg = 0;
    }
    if (c->last) { ClawItem v; ch_view(T, 0, j, &v); claw_item_forget(&v, &T->claw[c->last - 1]); if (!v.last_claw) c->last = 0; }
#undef S
}
CH_FN void ch_item_update(Trial *T, int j, const ChTiles *TL) { ch_item_update_s(T, j, TL, 0); }
/* (speed only) the frame's one shape list: item j's entries brought up to date after its update (the list is rebuilt
   when the item gained or lost a shape), carrier k's after its step */
#if SOLID_SKIP_SELF && SOLID_HOT
#define CH_ONE_LIST 1
#else
#define CH_ONE_LIST 0
#endif
CH_FN void ch_list_item(const Trial *T, ChShapes *S, signed char *ti, signed char *bi, int j) {
    const Item *it = &T->item[j]; const ChItem *c = &T->ci[j]; int nt, nb;
    int ht = c->on && !(it->prof == 49 && (it->box_mode != 1 || (CH_HELD_BOX && c->carried))), hb = c->on && it->prof == 49 && c->breg;
    if (ht != (ti[j] >= 0) || hb != (bi[j] >= 0)) { ch_shapes_ix(T, S, -1, ti, bi); return; }
    if (!ht && !hb) return;
    if (!hb) {   /* (speed only) the top alone: the fields ch_item_shapes writes that change; the rest are this item's already */
        SolidTop *s = &S->top[ti[j]];
        s->x = it->x; s->y = it->y; s->px = c->sx; s->py = c->sy; s->odx = it->x - c->sx; s->ody = it->y - c->sy; s->upd = T->rank_item[j];
        s->owner_on = CH_OWNER_ON(it); if (it->prof == 48) { s->oy = -it->press; s->poy = -c->spress; }
        solid_top_cells(s, s->hc); return; }
    ch_item_shapes(T, j, &S->top[ti[j] >= 0 ? ti[j] : 0], &S->box[bi[j] >= 0 ? bi[j] : 0], 1, &nt, &nb);
    if (hb) solid_box_kupd(&S->box[bi[j]], solid_box_rank(S->top, S->ntop, &S->box[bi[j]]));
}
CH_FN void ch_list_car(const Trial *T, ChShapes *S, int k) {
    int pos = (k == 1 && T->car_on[0]) ? 1 : 0, nc = (T->car_on[0] ? 1 : 0) + (T->car_on[1] ? 1 : 0);
    ch_car_shapes(T, k, &S->top[S->ntop - nc + pos], &S->side[2 * pos]);
}
/* the coin actors an explosion makes (main+0x1081e20, the explosion's start: the tiles hit, in this order, by
   main+0xe22210: the 3 x 3 box round the centre tile (rows from the top, columns from the left: seen in the serials
   of 4 explosions), then the segment (0, +2)..(0, -2), then (-2, 0)..(+2, 0); each coin tile hit becomes a coin
   actor (the making: not read). Each coin draws 4 numbers of the gameplay generator as it is made: 3 in the enemy
   base's create main+0x1286ee0 (read), and one whose top bit is its direction +0x26c (seen in 11 of 11 coins; the
   code that draws it is not found) */
/* (acc11) the enemy create's in-wall check (main+0x1286ee0's tail):
   the coin is not exempt (its vtable +0x2f0 = main+0x128d3d0 -> main+0x1290160(coin, 1, 0.0): version level 5 >= 3, the
   size main+0x128f9f0 (1 x 1: no record) < 4 rows), so main+0x1290160 runs: one horizontal segment per row of the size,
   from x - (1 * 8 - 2) to x + 6 at max(y + 0 + 8, y + 0 + |dx * tan(+0x69c = 0)| + 0.1) = y + 8, through the coin's
   line probe main+0x107a850 (main+0xe2d2e0 with sides 0xD, tiles and actors' shapes, the query's +2 byte 0: a segment
   that starts inside a closed shape hits there with sides 15, main+0xe2e2c0). A hit counts unless its sides are 8 or 4
   with a level angle (a horizontal segment never crosses a top or a bottom: parallel). In the wall: the create sends
   attack 13 (main+0x128f500), which puts the coin in state 4 (+0x520 bit 10, +0x524 bit 4: the dumps' 0x418 / 0x14 in
   the record of its creation frame; deleted two frames later). Its 4 draws are made before (the create's 3, Fall's
   enter). The shapes: registered P-switch boxes (class word 0x100000) and the static tiles that are not kind 0xe and
   have a 0x700000 field (main+0xe2d150 mode 0, the filter main+0x107aa80), **not** any shape whose class word has
   (& 0x700000) == 0x200000 (the carriers' sides 0x8200026, the items' tops, the one-way walls 0x10200020): the probe
   has a core (query +0x88 = the coin's bg-check), so main+0xe2d920 asks the side filter main+0xe20970 per asked side,
   and main+0x1290160 has marked the four side mask words (core+0x398 + 12 * side) with bit 23 around the probe, which
   main+0xe20970 reads as "refuse class 0x200000" ((word & 0x700000) == 0x200000 && byte 2 of the mask word & 0x80;
   the carriers' side segments read in heap1's heap dump: sides 1 / 2,
   class word 0x8200026). Checked: four game coins born across a carrier's left side live (020a212830, 0d800a08a8,
   1408c80c40, 2120100097). */
#ifndef CH_SQUASH_DRAW
#define CH_SQUASH_DRAW 1   /* (acc11) an up-and-down squash with no x step draws the facing (ch_bob_update, ch_coin_update) */
#endif
#ifndef CH_COIN_INWALL
#define CH_COIN_INWALL 1
#endif
CH_FN int ch_coin_inwall(const ChShapes *S, float x, float y) {
    float ax = x - 6.0f, bx = x + 6.0f, h = y + 8.0f, d;
    for (int i = 0; i < S->nbox; i++) { const SolidBox *q = &S->box[i];
        if (q->id >= 9000) continue;
        if (ch_cq_box(ax, bx, h, q->L, q->B, q->R, q->T, q->L + 8.0f, q->B, &d)) return 1; }
    for (int i = 0; i < SOLID_NSTATIC; i++) { const SolidStatic *q = &solid_static[i];
        if (solid_static_coin[i]) continue;
        if (!(q->att >> 20 & 7u) || (q->att & 0xffu) == 0xeu || (q->att & 0x700000u) == 0x200000u) continue;
        if (!ch_cq_cells(ax, bx, q->L, q->R) || !ch_cq_cells(h, h, q->B, q->T)) continue;
        if (q->poly) { if ((q->mask & 1) && solid_los_poly(ax, h, bx, h, q->ox, q->oy, q->x0, q->y0, q->x1, q->y1, q->mask, 1)) return 1; }
        else if (ch_cq_box(ax, bx, h, q->L, q->B, q->R, q->T, q->L, q->B, &d)) return 1;
    }
    return 0;
}
CH_FN void ch_coin_spawn(Trial *T, const ChShapes *S, float x, float y, uint32_t removed) {
    const signed char ord[13][2] = {{-1, 1}, {0, 1}, {1, 1}, {-1, 0}, {0, 0}, {1, 0}, {-1, -1}, {0, -1}, {1, -1}, {0, 2}, {0, -2}, {-2, 0}, {2, 0}};
    int cx = cr_floor16(x), cy = cr_floor16(y + 8.0f);
    for (int q = 0; q < 13; q++) {
        int c = cr_coin_at(cx + ord[q][0], cy + ord[q][1]), k;
        if (c < 0 || !(removed >> c & 1)) continue;
        if (T->ncoin >= CH_NCOIN) { T->gave |= CH_GU_COINEV; return; }
        k = T->ncoin++;
        {   uint32_t u = 0; for (int d = 0; d < 4; d++) u = item_rng_next(T->rng);
            item_coin_init(&T->coin[k], &T->cc[k], cx + ord[q][0], cy + ord[q][1], u >> 31, 600u + (uint32_t)k); }
        T->coin_on[k] = 1; T->coin_born[k] = T->t; T->coin_sx[k] = T->coin[k].x; T->coin_sy[k] = T->coin[k].y; CH_OPP0(T, k)
        if (CH_COIN_INWALL && S && ch_coin_inwall(S, T->coin[k].x, T->coin[k].y)) { T->coin_on[k] = 0;   /* (acc11) killed by its create */
#ifdef CH_COIN_DIEDRAW
            for (int d = 0; d < CH_COIN_DIEDRAW; d++) (void)item_rng_next(T->rng);
#endif
        }
    }
}
CH_FN void ch_bob_die(Trial *T, int i, const ChShapes *S) {
    Bob *b = &T->bob[i];
    uint32_t left = cr_blast(b->x, b->y, T->coins);
#if CH_HOPELESS
    if (!T->hl_t && T->t < CH_FLIP && T->ncoin == 0 && ch_hopeless(left, T->dead + 1)) T->hl_t = T->t;   /* the early stop (above),
                                                              before this death's loose coins draw from the generator */
#endif
    if (CH_COINS && left != T->coins && (T->t < CH_FLIP || T->t >= CH_UNFLIP)) ch_coin_spawn(T, S, b->x, b->y, T->coins & ~left);   /* (acc13: after
                                                              the switch's end the coins are coins again: taken as before the flip, not seen) */
    if (CH_COIN_GIVEUP && left != T->coins && T->t < CH_FLIP && !T->gave) { T->gave |= CH_GU_COIN; T->gave_t = T->t; }
    if (CH_BRK && T->t >= CH_FLIP && T->t < CH_UNFLIP) for (int q = 0; q < CR_NCOIN; q++) if ((T->coins & ~left) >> q & 1)
        T->brk = (T->brk & ~(0xfull << (4 * q))) | (4ull << (4 * q));   /* (acc10) a block actor in Break: ch_brk_touch */
    T->bob_on[i] = 2; T->dead++; T->coins = left;
    T->die_t[i] = T->t; T->die_x[i] = b->x; T->die_y[i] = b->y;
    T->blast_n[i] = 16;                                      /* its explosion box, from this update's hit phase on: the
       death sets +0x53c = 16; main+0x128acc0 counts it down before the state's execute, so state 4's update
       (main+0x1082350) reads 0 at D + 16 and asks for the delete (+0x52) in that update, and main+0xe28af0 refuses
       the pair in its phase: phases D .. D + 15 (dumps: +0x52 = 1 in the record where +0x53c is 0, three deaths;
       0200100408 at 3,360: Bob-omb 225 inside 221's box, not knocked out) */
}
/* a coin's rider bit on the note blocks: the bits after the trial's items (5 + nitem + k), none past bit 31 */
CH_FN uint32_t ch_coin_bit(const Trial *T, int k) { int b = 5 + T->nitem + k; return b < 32 ? 1u << b : 0u; }
/* one loose coin's update (main+0x135f740): after every item and carrier (profile 75 is not y-sorted), newest first,
   before the Bob-ombs */
CH_FN void ch_coin_update(Trial *T, int k, const ChTiles *TL, const ChShapes *S) {   /* S: ch_shapes(T, -1) as now (ch_frame) */
    Item *it = &T->coin[k]; float cx = 0.0f, cy = 0.0f; int sq;
    if (it->feet_link || !CH_FEET_LINK) solid_ride(S->top, S->ntop, S->box, S->nbox, it->on_id, it->on_box, it->on_pt, it->gx, it->gy, &cx, &cy);
    it->upd = 1 << 19;
    item_coin_step_pre(it, &T->cc[k], T->rng, cx, cy);
#if CH_COIN_FLIP
    /* (acc12) the flip's crush test, as a Bob-omb's (crush.md): the coin's move is the same enemy base main+0x1290e30,
       which calls main+0xd853f0(+0x254, *(actor+0xd00), flag) after the position step and before the query; the coin's
       object is of the Bob-omb's class (vtable main+0x28c5118: inset main+0xd85ac0 = 2.0) and its box
       *(*(obj+0x10)+0x248) is {8, 8, 6} (bottom, top, half-width; read in coinL_trace's dumps), so one segment
       x - 4 .. x + 4 at y + 8; a hit goes to vtable +0x2e8 = main+0x128d330 (the coin's is the enemy's: death record,
       cause 13, main+0x128e8f0): state 4, out. Not squashable (main+0x10bf7f0): +0x520 bit 10, +0x524 & 0x400010, +0x524
       bit 25, states 7, 11, 13, 14. Coins update before the Bob-ombs, so they meet the coin tiles as the frame starts.
       Seen in the 10b set: 3 coins on a remaining coin tile die at 4,931 (01e01002e2, 081a8a4900, 2115384002), 5 do not. */
    /* (acc17) CH_COIN_HELD_CRUSH: a coin a claw holds (state 16) is tested as well: the test main+0xd853f0 is in the post-move
       part of main+0x1290e30, which state 16 does not skip (only the speed part, l. 264; bob.md "0x1290e30" step 6 / 9), and
       state 16 is not among the unsquashable states; the items' and the Bob-ombs' tests never had the exclusion. Seen:
       1a5a004120@6 coin 602 held by claw 237 at (87.73, 1408.5) inside coin (5, 88) at 4,931: dead in the game's live log
       (+0x520 0x80001418), the claw's hand staying 22 above it. */
    if ((T->t == CH_FLIP || (CH_PBLOCK && T->t == CH_UNFLIP)) && (CH_COIN_HELD_CRUSH || it->state != 16 || ((it->f524 & 0x10080000u) == 0x80000u && (it->f658 & 1)))
        && !((it->f520 & 0x400u) || (it->f524 & 0x2400010u) || it->state == 7 || it->state == 11 || it->state == 13 || it->state == 14)
        && ch_crush_seg2(T, S, -1, it->x, it->y, cx, 8.0f, 8.0f, 6.0f)) { T->coin_on[k] = 0; if (CH_COIN_DEAD) T->coin_born[k] = -T->t; return; }
#endif
    if (CH_BRK && CH_BRK_GIVEUP && T->brk && ch_brk_touch(T, T->coin_sx[k], T->coin_sy[k] + 1.0f + 0.02f, it->x, it->y + 1.0f, 2.8f, 6.0f, it->y)) { T->gave |= CH_GU_BUMP; if (!T->gave_t) T->gave_t = T->t; }   /* (acc10) */
    {   uint32_t bit = ch_coin_bit(T, k);
        sq = item_coin_collide(it, T->coin_sx[k], T->coin_sy[k], &TL->T, S->top, S->ntop, S->box, S->nbox, S->side, S->nside, &T->blocks, T->t, bit);
        if (!bit && it->feet_last && it->y == BOB_FLOOR_Y - 1.0f) T->gave |= CH_GU_RIDERBIT; }
    if (it->gap) T->gave |= CH_GU_PART;
    if (CH_SQUASH_DRAW && sq == 2) { float d = it->x - T->coin_sx[k], m = d < 0.0f ? -d : d; if (m < 0.001f) (void)item_rng_next(T->rng); }   /* (acc11) as ch_bob_update: the coin's move is the same enemy base main+0x1290e30 */
    if (sq) { T->coin_on[k] = 0; if (CH_COIN_DEAD) T->coin_born[k] = -T->t; }   /* squashed (the death: state 4; out of play); (acc17) coin_born < 0: the frame it died */
    else if (it->state != 16 && item_coin_life(&T->cc[k])) T->coin_on[k] = 0;   /* (acc11: +0x121c is 0 while the Crane handler holds it) */   /* the delete request: no pair in this hit phase (main+0xe28af0) */
    /* (acc15) the coin forgets its last claw by distance as every enemy-base actor does: its vtable +0x58 is the enemy's
       main+0x128b250 (coin vtable main+0x2930180 slot 11), which calls main+0xd85220 on the carry component when its
       +0x18 is set (claw.md "The last claw is also forgotten by distance"; ch_item_update and ch_bob_update have it).
       Without it a coin a claw had let go was never taken by that claw again (33d5ac0088 3,010, 257e480a04 3,999,
       27381d0001 3,353: played runs). comp+0x34 = 30 is the items' value, not read for the coin: those three fit it. */
    if (CH_COIN_FORGET && T->coin_on[k] && T->coin_last[k]) { ClawItem v; ch_view(T, 2, k, &v); claw_item_forget(&v, &T->claw[T->coin_last[k] - 1]); if (!v.last_claw) T->coin_last[k] = 0; }
}
/* A carrier's side throws a Bob-omb from inside the Bob-omb's own query (read 2026-11-15, mach4): every line-test hit of a
   side sensor on a carrier's side shape (outside the first vertical pass) puts the shape in the query's first touch list
   (main+0xe2b3c0 -> main+0xe26fa0); the end of that sweep (main+0xe1cd80) calls its wall callback +0x388 =
   main+0x137ffa0 (main+0xe24630), which maps the sensor to a side through main+0x2320460 {1, 0, 3, 2} (right sensor 1,
   left 0) and calls main+0x13db8f0: nothing if +0x2e4 != 0 or +0x358 -> +8 is 0 (non-zero for Bob-ombs: the hit
   phase's throw needs it too), or the actor's vtable +0x1e8 = main+0x128cae0 (side, carrier, 1) refuses (the same test
   as the hit phase's: state 14, +0x524 bits 4 / 29, +0x528 bit 20, +0x520 bit 10, +0x52c bit 30; while +0xc38 > 0 not
   while it moves the way it would be thrown, x - +0x304 with x the place being resolved); nothing for the actor the
   carrier stands on (+0x16c0: none here) or one in its recent list (springs only); then +0x2e4 = 2 and vtable +0x1e0
   (main+0x128c9f0: the throw, 0x40000 for side 1). Items never get here (main+0xe20970 refuses the carriers' side shapes
   to their sensors). 04e2420220 Bob-omb 222 at 2,818: moving right +0.38 over the update (the hit phase refuses) but
   -2.11 at its query: the game throws it there (+0x2e4 2, +0xc38 4, +0x658 0x80000). Needs Bob.stouch (bob.h, solid.h:
   "Wanted"). Not modelled: the carrier's own reaction (speed, its machine to Start), as for the hit-phase throw. */
#ifndef CH_SIDE_LAUNCH
#if defined(SOLID_HAS_FTOP) && defined(BOB_HAS_STOUCH)
#define CH_SIDE_LAUNCH 1   /* needs SolidHit.stouch and Bob.stouch (solid.h, bob.h: Wanted (mach4 a, b)) */
#else
#define CH_SIDE_LAUNCH 0
#endif
#endif
/* (acc17) CH_LAUNCH_FIRST [G]: the side throw runs in the query's side casts (the wall callback main+0x137ffa0 ->
   main+0x13db8f0), and the note blocks' contact callbacks at the end of the final feet cast, which comes after the sides
   (main+0xe19390's order; main+0xe24630), so a Bob-omb thrown off a carrier's side while its feet touch a note block
   that holds it is thrown first and held second: +0x524 bit 20 and +0x658 |= 0xb stay (the throw clears them when it
   comes last). Seen and dumped: 2731be0080 Bob-omb 225 at 3,295 (runs/acc17d7_trace: +0x658 0x4200b, +0x524 0x100008,
   state 0 on the next update; the model had 0x42000 / 8 and threw it up again). */
#ifndef CH_LAUNCH_FIRST
#define CH_LAUNCH_FIRST 1
#endif
#if CH_SIDE_LAUNCH
CH_FN void ch_side_launch(Trial *T, int i, const ChShapes *S, float qx) {
    Bob *b = &T->bob[i];
    for (int d = 0; d < 2; d++) for (int q = 0; q < S->nside && q < 32; q++) if (b->stouch[d] >> q & 1) {
        uint32_t side = d == 0 ? 1u : 0u;
        if (S->side[q].id != 258 && S->side[q].id != 260) continue;
        if (b->t2e4 != 0) continue;
        if (b->state == 14 || (b->f524 & 0x10u) || (b->f528 & 0x100000u) || (b->f524 & 0x20000000u) || (b->f520 & 0x400u)) continue;
        if (b->tc38 > 0) { float sg = side == 1 ? -1.0f : 1.0f; if (0.0f < sg * (qx - T->bob_px[i])) continue; }
        bob_ev_side_throw_q(b, side);
    }
}
#endif
CH_FN void ch_bob_update(Trial *T, int i, const ChTiles *TL, const ChShapes *S) {   /* S: ch_shapes(T, -1) as now (ch_frame) */
    Bob *b = &T->bob[i]; float px = b->ox, py = b->oy, cx = 0.0f, cy = 0.0f, ey;
    if (T->bob_t2e0[i] > 0) T->bob_t2e0[i]--;                /* the enemy base's update (0x128acc0) */
    if (T->bob_t2a8[i] > 0) T->bob_t2a8[i]--;                /* (where it counts down: not read; taken as here) */
    T->bob_px[i] = b->ox;
    /* the ride (as bob.h's bob_step_solid: solid_ride), only while linked (item.h item_feet_link; the same enemy base) */
    if (T->bob_link[i] || !CH_FEET_LINK) solid_ride(S->top, S->ntop, S->box, S->nbox, b->on_id, b->on_box, b->on_pt, b->gx, b->gy, &cx, &cy);
#ifdef CH_EXP_NORIDE_LAST
    if (T->t == CH_FLIP) cx = cy = 0.0f;                     /* (experiment only: seen, not read; chamber.md) */
#endif
    bob_step_pre(b, cx, cy);
    if (b->fuse_die) { ch_bob_die(T, i, S); return; }       /* (acc13) its fuse ran out (bob.h BOB_FUSE): dies where the ride left it */
    if (T->t == CH_FLIP || (CH_PBLOCK && T->t == CH_UNFLIP)) {   /* the P-switch's flip (crush.md): before the collision; (acc13) and
                                                              its end, when the P-blocks close (the same test: main+0x1290e30 -> main+0xd853f0) */
        if (CH_CRUSH_SEG == 2 ? ch_crush_seg2(T, S, -1, b->x, b->y, cx, 3.0f, b->state == 2 ? 14.9f : 8.0f, 7.9f) : CH_CRUSH_SEG ? ch_crush_seg(b->x, b->y, cx, T->coins, 3.0f, b->state == 2 ? 14.9f : 8.0f, 7.9f) : cr_hit(b->x, b->y, T->coins, b->state == 2 ? 14.9f : 8.0f)) { ch_bob_die(T, i, S); return; }
    }
    ey = b->y;
    if ((b->f658 >> 38) & 1u) ey = py;   /* (solid4) a query after a stuck one starts from +0x304/+0x308 (bob_collide) */
    { float qx = ((b->f658 >> 38) & 1u) ? px : b->x;   /* the actor's +0x230 while its query runs (written back only at the end) */
    SolidHit h;
    float ey_q = 0.0f;
    if (CH_LAUNCH_FIRST) bob_collide_q0(b, px, py, &TL->T, S->top, S->ntop, S->box, S->nbox, S->side, S->nside, &T->blocks, T->t, ch_rider_bit(1, i), &h, &ey_q);
    else bob_collide_q(b, px, py, &TL->T, S->top, S->ntop, S->box, S->nbox, S->side, S->nside, &T->blocks, T->t, ch_rider_bit(1, i), &h);
    if (CH_BRK && CH_BRK_GIVEUP && T->brk && ch_brk_touch(T, px, py + 0.02f, b->x, ey, 4.0f, 7.9f, ey)) { T->gave |= CH_GU_BUMP; if (!T->gave_t) T->gave_t = T->t; }   /* (acc10) */
    else if (CH_BRK && BOB_BUMP && T->brk && b->t2bc == 0 && (b->state == 0 || (BOB_BUMP_S12 && b->state == 12) || (BOB_BUMP_S16 && b->state == 16 && b->fuse_st == 0))) {   /* (acc12) the bump attack main+0x138dc50: +0x2bc = 8, +0x2c0 the facing */
        int q = ch_brk_touch(T, px, py + 0.02f, b->x, ey, 4.0f, 7.9f, ey);
        if (q) { const signed char CT[CR_NCOIN][2] = CR_COIN_TILES; b->t2bc = 8; b->bump_face = qx < (float)(CT[q - 1][0] * 16) + 8.0f ? 1u : 0u; } }
#if CH_SIDE_LAUNCH
    ch_side_launch(T, i, S, qx);     /* (acc8) inside the query: before main+0x1079e20's flags and vy (bob.h bob_collide_q) */
#else
    (void)qx;
#endif
    if (CH_LAUNCH_FIRST) bob_collide_q1(b, &TL->T, S->box, &T->blocks, T->t, ch_rider_bit(1, i), &h, ey_q);   /* (acc17) the note blocks' touches come after the side throw */
    bob_collide_post(b, S->top, S->box, &h);
    }
    bob_state_hook(b);   /* (acc7) the state's post-collision hook (bob.h) */
    T->bob_link[i] = (ITEM_STUCK_NOLINK && ((b->f658 >> 38) & 1u)) ? 0 : (uint8_t)item_feet_link(b->y, T->bob_qy[i], ey); T->bob_qy[i] = b->y;   /* (acc12: a stuck query joins no list) */
#ifdef CH_EXP_NOLINK_BLOCK
    if (T->t == CH_FLIP - 1 && cr_hit(b->x, b->y, T->coins, b->state == 2 ? 14.9f : 8.0f)) T->bob_link[i] = 0;   /* (experiment only) */
#endif
    bob_step_post(b);
    b->ox = b->x; b->oy = b->y;
    if (b->gap) T->gave |= CH_GU_PART;
#ifdef CH_BOB_BUMP
    ch_stack_bump(T, b->f658, b->on_id, b->y + 15.9f, 1000);      /* (a Bob-omb as the bumper: wrong, seen cls3d 0000010b01 225 on spring 130 at 2,705: the game's spring keeps its vy) */
#endif
    if (T->bob_last[i]) { ClawItem v; ch_view(T, 1, i, &v); claw_item_forget(&v, &T->claw[T->bob_last[i] - 1]); if (!v.last_claw) T->bob_last[i] = 0; }   /* (0xd85220 after its update, as for items) */
    /* (acc11) the up-and-down squash's facing (main+0x1290e30 at 0x1292688..0x12926f4, read in the machine code): after
       main+0xd822a0 the attack 13 / 14 (main+0x128f500) takes the facing from the x step x - +0x304 (left when it is
       negative), or, when |x - +0x304| < 0.001 (main+0x2319504), from one draw of the gameplay generator (bit 0). The
       sideways squash (main+0xd827a0, 0x1292630) takes the facing slot +0x158 and draws nothing. The draw comes before the
       death and so before its coins' draws (seen: the create's +0x5f4 of the coins after such a death is one draw later:
       15460080c0, 01202c2c10, 009214102a's second death; heap dump of 15460080c0 after 4,295: 5 draws). */
    if (CH_SQUASH_DRAW && b->squash == 2) { float d = b->x - T->bob_px[i], m = d < 0.0f ? -d : d; if (m < 0.001f) (void)item_rng_next(T->rng); }
    if (b->squash) ch_bob_die(T, i, S);
}
/* the frame's order of items and carriers: base order (profile ascending, newest first), then sorted by y at the
   start of the frame, lowest first, stable (item.md "Update order"). Codes: item j -> j, carrier k -> 100 + k. */
CH_FN int ch_order(const Trial *T, int *ord, const float *key) {   /* key[j]: item j's y when the frame began */
    int n = 0, base[CH_NITEM + 2], nb = 0;
    for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) {   /* springs before P-switches, higher serial first */
        int p = nb++;
        while (p > 0) { const Item *a = &T->item[base[p - 1]], *b = &T->item[j];
            if (a->prof < b->prof || (a->prof == b->prof && a->serial > b->serial)) break;
            base[p] = base[p - 1]; p--; }
        base[p] = j;
    }
    if (T->car_on[1]) base[nb++] = 101;
    if (T->car_on[0]) base[nb++] = 100;
    for (int q = 0; q < nb; q++) {
        int e = base[q], pos = n;
        float y = e >= 100 ? T->car[e - 100].tr.y : key[e];
        for (int r = 0; r < n; r++) { int f = ord[r]; float fy = f >= 100 ? T->car[f - 100].tr.y : key[f]; if (fy > y) { pos = r; break; } }
        for (int r = n; r > pos; r--) ord[r] = ord[r - 1];
        ord[pos] = e; n++;
    }
    return n;
}
/* (acc13) The pairs whose creation order can matter. In the model two items of one profile are ordered by their serials
   only in ch_order's base order, which decides the frame's order only between items whose sort keys (y at the start of
   the frame) are equal: every other order the model takes (rank_item and what reads it: the y order, the hit phase's list
   places, the claws' sensor order, the shapes' upd, the carriers' slots, CH_RIDE_ORDER, CH_TOP_PREV) follows from that
   order. So a pair is noted in every frame in which the two are tied (same profile, same key, both in play) and closer
   than CH_ORD_NEAR in x: an order between them can only change something that reads both (a query meeting both shapes,
   one riding or touching the other, a Bob-omb's box or a claw's reach or a carrier's top or a note block or a spring's
   rider list holding both): within CH_ORD_NEAR (two half widths, a third actor's box between them, the steps), and,
   at any distance, two claw candidates at exactly the same distance from the hand (the claws' sensor order: the later
   wins a tie; noted in ch_hit_decide). Over-reports (most tied pairs
   never meet); misses none of the model's own decisions. Tied items are adjacent in the sorted list (the base order
   keeps a profile together; carriers come after items). */
CH_FN void ch_order_note(Trial *T, const int *ord, int n, const float *key) {
    for (int a = 0; a < n; a++) {
        int ja = ord[a]; if (ja >= 100) continue;
        for (int b = a + 1; b < n; b++) {
            int jb = ord[b]; if (jb >= 100 || key[jb] != key[ja] || T->item[jb].prof != T->item[ja].prof) break;
            if (ja < 2 || jb < 2) continue;   /* (the claws' springs 229, 238 are not dropped items: their order is fixed) */
            { float dx = T->item[ja].x - T->item[jb].x; if (dx < 0.0f) dx = -dx; if (!(dx < CH_ORD_NEAR)) continue; }
            ch_order_add(T, ja, jb);
        }
    }
}
/* (acc13) the accessor: the noted pairs as item indices (out[q][0] < out[q][1]); returns their number, or -1 when the list
   overflowed (then try every order, or treat the trial as order-dependent). ch_item_group_pos gives an item's place in
   trial_init_order's rank arrays: *grp 0 springs (srank), 1 P-switches (prank), *pos the index into that array. */
CH_FN int trial_order_pairs(const Trial *T, uint8_t (*out)[2]) {
    for (int q = 0; q < T->nordp; q++) { out[q][0] = T->ordp[q][0]; out[q][1] = T->ordp[q][1]; }
    return T->ordovf ? -1 : T->nordp;
}
CH_FN void ch_item_group_pos(const Trial *T, int j, int *grp, int *pos) {
    int ns = 0, np = 0, i = -1;
    for (int q = 2; q < T->nitem; q++) { if (T->item[q].prof == 48) { if (q == j) i = ns; ns++; } else { if (q == j) i = np; np++; } }
    *grp = T->item[j].prof == 48 ? 0 : 1;
    *pos = *grp == 0 ? i : np - 1 - i;   /* (P-switches: the standard order is tile x descending, the index order ascending) */
}
CH_FN void ch_claw_events(Trial *T, int k, int ev, int kind, int idx) {
    if (ev & CLAW_EV_REFUSE) T->gave |= CH_GU_CLAW;
    if (idx < 0) return;
    if (kind == 1 && T->bob_on[idx] != 1) return;            /* a dead / knocked-out Bob-omb: nothing on its side */
    if (ev & CLAW_EV_LET_GO) { if (kind == 0) ch_item_let_go(T, idx, k); else if (kind == 2) ch_coin_let_go(T, idx, k); else { T->bob_last[idx] = (uint8_t)(k + 1); bob_ev_claw_release(&T->bob[idx]); } }
    if (ev & CLAW_EV_TOOK) { if (kind == 0) ch_item_take(T, idx, k); else if (kind == 2) ch_coin_take(T, idx, k); else bob_ev_claw_take(&T->bob[idx]); }
    if (ev & CLAW_EV_PUT) { if (kind == 0) { T->item[idx].x = T->claw[k].out_x; T->item[idx].y = T->claw[k].out_y; }
                            else if (kind == 2) { T->coin[idx].x = T->claw[k].out_x; T->coin[idx].y = T->claw[k].out_y; }
                            else bob_ev_claw_place(&T->bob[idx], T->claw[k].out_x, T->claw[k].out_y); }
}
#ifndef CH_TRACE
#define CH_TRACE(T, where, a) ((void)0)   /* a checker's hook: (trial, place in the frame, actor index) */
#endif
#ifndef CH_SWITCH_TAKE_LOS
#define CH_SWITCH_TAKE_LOS 1
#endif
/* the coins still in the tile map as solid tiles (4,931): does the claw's line of sight from (ax, ay) to the hand
   (bx, by) cross one? Each as a course tile box (solid_static's form: the four faces under the mask, or A inside) */
CH_FN int ch_coin_los(const Trial *T, float ax, float ay, float bx, float by) {
    const signed char CT[CR_NCOIN][2] = CR_COIN_TILES; int mask = solid_los_mask(ax, ay, bx, by);
    for (int q = 0; q < CR_NCOIN; q++) if ((T->coins >> q & 1) && T->t < CH_UNFLIP) {   /* (acc13: coins again from CH_UNFLIP) */
        float L = (float)(CT[q][0] * 16), B = (float)(CT[q][1] * 16);
        if (solid_los_box(ax, ay, bx, by, L, B, L, B, L + 16.0f, B + 16.0f, mask)) return 1;
    }
    return 0;
}
/* (acc10) a set-off's pass inside an actor's query lets go / launches the block's other riders at once (bob.h
   bob_block_touch_at, BobBlocks.xrel / xlaunch): applied right after that actor's update, release first */
CH_FN void ch_block_events(Trial *T) {
    uint32_t rel = T->blocks.xrel, launch = T->blocks.xlaunch;
    T->blocks.xrel = T->blocks.xlaunch = 0;
    for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) { uint32_t m = ch_rider_bit(1, i); if (rel & m) bob_note_release(&T->bob[i]); if (launch & m) bob_note_launch(&T->bob[i]); }
    for (int j = 0; j < T->nitem && j < 27; j++) if (T->ci[j].on) { uint32_t m = ch_rider_bit(0, j); if (rel & m) item_note_release(&T->item[j]); if (launch & m) item_note_launch(&T->item[j]); }
    for (int k = 0; k < T->ncoin; k++) if (T->coin_on[k]) { uint32_t m = ch_coin_bit(T, k); if (rel & m) item_note_release(&T->coin[k]); if (launch & m) item_coin_note_launch(&T->coin[k]); }
}
#define CH_BLOCK_EVENTS(T) do { if ((T)->blocks.xrel | (T)->blocks.xlaunch) ch_block_events(T); } while (0)
/* (acc13) whether a trial runs on past CH_END: fewer than five counted, and the lit tiles freed plus 4 per Bob-omb still
   in play reach CH_LATE_NEED. A trial that stops there keeps today's result word. */
/* (coordinator, 2026-11-17) CH_LATE_COVER 1: run on only with at most CH_LATE_ALIVE Bob-ombs still in play, and only if
   the lit tiles still missing could be freed by that many explosions (late_cover.h: the fewest explosions for each set
   of missing tiles; a late knock-out counts a Bob-omb but frees nothing). With five in play and nothing freed a clear
   by late deaths alone is possible on paper and never seen; this keeps the trials that run on to a fraction of a
   percent, so the search pays almost nothing for the late part. 0: the worker's rule (CH_LATE_NEED). */
#ifndef CH_LATE_COVER
#define CH_LATE_COVER 1
#endif
#ifndef CH_LATE_ALIVE
#define CH_LATE_ALIVE 2
#endif
#if CH_LATE && CH_LATE_COVER
#include "late_cover.h"
#endif
CH_FN int ch_late_worth(const Trial *T) {
    int f = 0, alive = 0; uint32_t freed = ~T->coins & CR_LIT;
    for (int i = 0; i < 13; i++) f += (int)(freed >> i & 1u);
    for (int i = 0; i < CH_NBOB; i++) alive += T->bob_on[i] == 1;
#if CH_LATE && CH_LATE_COVER
    return T->dead < CH_NBOB && alive > 0 && alive <= CH_LATE_ALIVE && (int)LATE_COVER_NEED[T->coins & CR_LIT] <= alive;
#else
    return T->dead < CH_NBOB && alive > 0 && f + 4 * alive >= CH_LATE_NEED;
#endif
}
/* (acc15) TWO P-SWITCHES AT ONE PLACE [G] (the P-switch's hit callback main+0x13ea980 -> main+0x135dc20(self, partner's
   owner), read in full in extracted/decomp303/0135dc20.c; hit.md had it as "not met"). In the hit phase, for a pair of
   item colliders: the partner must be of class main+0x2853080 and both owners' vtable +0x5d0 must answer 1 (the
   P-switch's main+0x13d71f0 does; the spring's main+0x135b600 answers 0, the coin's slot is another function: so only
   P-switch with P-switch here). Then, with self's +0xd28 < 1 or +0xd67 == 0 (both 0 in every dumped row: taken as
   always; what sets them is not read): self's +0x6e8 object's mode +0x148 must be 0 (its box is on) and its +0x658 must
   have all of bits 0, 12, 13 and 24 (0x1003001: on the ground, under a ceiling); the two positions less than 1.0 apart
   (sqrt(dx^2 + dy^2 + 0)). Then a puff (main+0x135c4c0, presentation) and the delete request self+0x52 = 1. Each of the
   two is tested as self. Before it in the callback: nothing in state 5 or 9, nothing with +0x525 bit 7.
   The dump (runs/acc15d1_trace/03f5f80008@96.mem, P-switches 162 and 176 at (56, 1558) under the one-way ceiling): +0x52
   = 1 in both in the row of 3,390, the first frame both boxes are on; the row of 3,391 is the same bytes (+0x404 has
   not counted: no update), no row from 3,392. So it is asked in the hit phase of frame f and the actor never updates
   again; its shapes are out from f + 1 as well (CH_PDUP_GONE 1): with them left in during f + 1 (2), 1f63490500 differs
   on 3,576 (P-switch 176, which is not deleted, is pushed 3 px by the box of the deleted 170; in the game it is not),
   with 1 that trial, 03f5f80008 and 3f32c00144 are bitwise exact to the end. */
CH_FN void ch_pswitch_dup(Trial *T) {
    uint64_t del = 0;
    for (int j = 2; j < T->nitem; j++) {
        const Item *a = &T->item[j]; float bestok = 0.0f;
        if (a->prof != 49 || !T->ci[j].on || T->ci[j].pdel || T->ci[j].carried) continue;
        if (a->state == 5 || a->state == 9 || (a->f524 & 0x8000u)) continue;
        if (a->box_mode != 0 || ((uint32_t)a->f658 & 0x1003001u) != 0x1003001u) continue;
        for (int k = 2; k < T->nitem; k++) {
            const Item *b = &T->item[k]; float dy, dx, q;
            if (k == j || b->prof != 49 || !T->ci[k].on || T->ci[k].pdel || T->ci[k].carried) continue;
            dy = b->y - a->y; dx = b->x - a->x; q = dx * dx + dy * dy + 0.0f;
            if (sqrtf(q) < 1.0f) { bestok = 1.0f; break; }
        }
        if (bestok != 0.0f) del |= 1ull << j;
    }
    for (int j = 2; j < T->nitem; j++) if (del >> j & 1) T->ci[j].pdel = (uint16_t)T->t;
}
/* (acc14) item j's stuck bit (+0x658 bit 38 = its core+0x2bc bit 8 at its latest query) in the owners' set (solid.h
   SOLID_OWNER_STUCK); an item out of play is clear */
CH_FN void ch_ostk_set(const Trial *T, uint32_t *w, int j) {
    unsigned k = solid_ostk_bit((int)T->item[j].serial);   /* (acc17) SOLID_OSTK_238: spring 238 has a bit too */
    if (k >= 128u) return;
    if (T->ci[j].on && ((T->item[j].f658 >> 38) & 1u)) w[k >> 5] |= 1u << (k & 31u); else w[k >> 5] &= ~(1u << (k & 31u));
}
CH_FN void ch_frame(Trial *T, const ChHit *given) {
    int32_t t = T->t; ChTiles TL; int ord[CH_NITEM + 2], n; uint32_t launch, release; ChHit h; float key[CH_NITEM];
    if (CH_PDUP) for (int j = 2; j < T->nitem; j++) if (T->ci[j].pdel && T->ci[j].on && t >= (int32_t)T->ci[j].pdel + CH_PDUP_GONE) T->ci[j].on = 0;   /* (acc15) ch_pswitch_dup */
    if (CH_PBLOCK && t == CH_FLIP) T->coins |= 0x80000000u;   /* (acc13) the P-blocks open with the switch */
    if (CH_PBLOCK && t == CH_UNFLIP) T->coins &= ~0x80000000u;
    ch_tiles(&TL); if (t >= CH_FLIP && t < CH_UNFLIP) TL.T.blk = &T->coins;   /* (acc6) the coin blocks in every static cast from the flip on */
    if (SOLID_NOTE_BOX) TL.T.nout = &T->blocks.out;          /* (acc14) the note tiles out while their actor is */
    uint32_t ostk[4] = {0u, 0u, 0u, 0u};                     /* (acc14) the items' stuck bits (solid.h SOLID_OWNER_STUCK), kept */
    if (SOLID_OWNER_STUCK) { for (int j = 0; j < T->nitem; j++) ch_ostk_set(T, ostk, j); TL.T.ostk = ostk; }   /* up to date below */
    /* loads [C]: the parts' start states (claw_init, carrier_init, chamber_init.h) on their load updates; they run
       from the next update */
    if (t == 2259) for (int i = 0; i < CH_NBOB; i++) {
        const unsigned char *src = i == 0 ? CH_INIT_BOB_221 : i == 1 ? CH_INIT_BOB_222 : i == 2 ? CH_INIT_BOB_223 : i == 3 ? CH_INIT_BOB_224 : CH_INIT_BOB_225;
        { unsigned char *d = (unsigned char *)&T->bob[i]; for (unsigned q = CH_INIT_BOB_SIZE; q < sizeof(Bob); q++) d[q] = 0; }
        ch_copy(&T->bob[i], src, CH_INIT_BOB_SIZE); T->bob[i].ox = T->bob[i].x; T->bob[i].oy = T->bob[i].y; T->bob_on[i] = 1;
        T->bob_qy[i] = T->bob[i].y; T->bob_link[i] = 0; }
    if (t == 2267) { claw_init(&T->claw[0], 0); T->claw_on[0] = 1; ch_copy(&T->item[0], CH_INIT_ITEM_229, CH_INIT_ITEM_SIZE);
        T->ci[0].on = 1; T->ci[0].carried = 1; T->ci[0].sx = T->item[0].x; T->ci[0].sy = T->item[0].y; T->ci[0].psx = T->ci[0].sx; T->ci[0].psy = T->ci[0].sy; }
    if (t == 2279) { claw_init(&T->claw[1], 1); T->claw_on[1] = 1; ch_copy(&T->item[1], CH_INIT_ITEM_238, CH_INIT_ITEM_SIZE);
        T->ci[1].on = 1; T->ci[1].carried = 1; T->ci[1].sx = T->item[1].x; T->ci[1].sy = T->item[1].y; T->ci[1].psx = T->ci[1].sx; T->ci[1].psy = T->ci[1].sy; }
    if (t == 2311) { carrier_init(&T->car[0], 0); T->car_on[0] = 1; T->car_sx[0] = T->car[0].tr.x; T->car_sy[0] = T->car[0].tr.y; }
    if (t == 2315) { carrier_init(&T->car[1], 1); T->car_on[1] = 1; T->car_sx[1] = T->car[1].tr.x; T->car_sy[1] = T->car[1].tr.y; }
    if (t <= 2200) { T->t++; return; }                      /* the dropped items' start state is the end of 2200 */
    /* the order list is rebuilt at the start of the frame, before any actor's update (main+0xd5f1f0: the sort keys are
       +0x234 as the last frame left them; 2028400828 at 3,131: claw 228's pass 1 lowered its P-switch 166 below spring
       118 held by claw 237, but the spring still updated first and met 166's box at its last registration) */
    for (int j = 0; j < T->nitem; j++) key[j] = T->item[j].y;
    /* pass 1: claws 237 then 228 (newest first) */
    for (int k = 1; k >= 0; k--) if (T->claw_on[k]) {
        int kind = 0, idx = T->claw[k].held ? ch_find(T, T->claw[k].held, &kind) : -1, ev; ClawItem v, *vp = 0;
        if (idx >= 0) { ch_view(T, kind, idx, &v); vp = &v; }
#if CH_SWITCH_TAKE_LOS
        /* the take (main+0x13e87c0) runs "can it be taken" again (the component's vtable +0 = main+0x10be860, whose
           line of sight is main+0xd84ff0 -> main+0xe2d2e0), against the world as pass 1 of this frame sees it: the
           actors are where the hit phase saw them, but on 4,931 every coin left is a solid tile (chamber.md "The switch
           frame" (b); the crush test reads them through the same main+0xe2d2e0). A candidate whose segment from its
           centre (x, y + 8) to the hand crosses one is not taken (+0x5f8 = 0). acc5: 082000000a claw 237 / Bob-omb 222
           at 4,931 and six more of the 3+ set. */
        if (idx >= 0 && t >= CH_FLIP && t < CH_UNFLIP && !T->claw[k].hold && ch_coin_los(T, v.x + v.cx, v.y + v.cy, T->claw[k].hx, T->claw[k].hy)) v.can_take = 0;
#endif
        ev = claw_update(&T->claw[k], vp, CH_MARIO_X, CH_MARIO_Y);
        ch_claw_events(T, k, ev, kind, idx);
        CH_TRACE(T, 1, k);
    }
    /* note-block bounce actors (profile 36: after the claws (28), before items and Bob-ombs; ascending profile) */
    bob_blocks_frame(&T->blocks, t, &launch, &release);
    if (CH_BRK && T->brk) ch_brk_frame(T);   /* (acc10) the breaking coin blocks (profile 43, after 36) */
    for (int i = 0; i < CH_NBOB; i++) if (T->bob_on[i] == 1) { uint32_t m = ch_rider_bit(1, i); if (release & m) bob_note_release(&T->bob[i]); if (launch & m) bob_note_launch(&T->bob[i]); }
    for (int j = 0; j < T->nitem && j < 27; j++) if (T->ci[j].on) { uint32_t m = ch_rider_bit(0, j); if (release & m) item_note_release(&T->item[j]); if (launch & m) item_note_launch(&T->item[j]); }
    for (int k = 0; k < T->ncoin; k++) if (T->coin_on[k]) { uint32_t m = ch_coin_bit(T, k); if (release & m) item_note_release(&T->coin[k]); if (launch & m) item_coin_note_launch(&T->coin[k]); }
    /* items and carriers by y */
    n = ch_order(T, ord, key);
    if (CH_ORD_PAIRS) ch_order_note(T, ord, n, key);
    for (int q = 0; q < n; q++) { if (ord[q] >= 100) T->rank_car[ord[q] - 100] = q; else T->rank_item[ord[q]] = q; }
#if CH_ONE_LIST
    ChShapes SA; signed char sa_t[CH_NITEM], sa_b[CH_NITEM];
    ch_shapes_ix(T, &SA, -1, sa_t, sa_b);
#endif
    for (int q = 0; q < n; q++) {
        int e = ord[q];
        if (e >= 100) { int k = e - 100; T->car_sx[k] = T->car[k].tr.x; T->car_sy[k] = T->car[k].tr.y; carrier_step(&T->car[k]); hit_slots_step(&T->slots[k]);
#if CH_ONE_LIST
            ch_list_car(T, &SA, k);
#endif
        }
#if CH_ONE_LIST
        else if (CH_PDUP && T->ci[e].pdel) { T->item[e].upd = q; }   /* (acc15) its delete is asked: no update, its shapes stay */
        else { T->item[e].upd = q; CH_OPP(T, TL, opp_item, e) ch_item_update_s(T, e, &TL, &SA); if (SOLID_OWNER_STUCK) ch_ostk_set(T, ostk, e); CH_BLOCK_EVENTS(T); ch_list_item(T, &SA, sa_t, sa_b, e); CH_TRACE(T, 2, e); }
#else
        else if (CH_PDUP && T->ci[e].pdel) { T->item[e].upd = q; }
        else { T->item[e].upd = q; CH_OPP(T, TL, opp_item, e) ch_item_update(T, e, &TL); if (SOLID_OWNER_STUCK) ch_ostk_set(T, ostk, e); CH_BLOCK_EVENTS(T); CH_TRACE(T, 2, e); }   /* (the mover's rank for solid.h's cell-list order) */
#endif
#ifdef CH_SA_CHECK
        CH_SA_CHECK(T, &SA);
#endif
    }
    /* +0x530 bit 5 [read: the enemy base update main+0x128acc0 copies it from its +0x6e8 object's flags +0x120 bit 7
       right after main+0x107cbc0, which sets that bit when an enemy-class rider on one of the item's shapes has a
       +0x6e8 object answering vtable +0x20 = main+0x1380320 (object mode +0x148 == 0): a spring (mode always 0) or a
       P-switch whose box is on; Bob-ombs have no such object]. The riders are taken as the items standing on it at
       the end of the last frame (the shapes' rider lists: solid.h's) */
    {   uint64_t onm[CH_NITEM];   /* (each rider k found its item by serial: ch_item_of_serial; speed only) */
        for (int j = 0; j < T->nitem; j++) onm[j] = 0;
        /* (acc17) CH_SRODE_LINK: a rider is in a shape's rider list only when its last query linked it: not a stuck query
           (ITEM_STUCK_NOLINK), not a pushed-through feet record (record +1 clear: main+0xe19390 l. 1570-1690, condition 1;
           ITEM_PT_NOOWNER), and with the move condition (item_feet_link). The model counted every item whose feet record
           named the shape. Dumped: 3e67780400@92 (runs/acc17d18_trace): claw spring 238, stuck with a pushed-through feet
           record on P-switch 150, is not its rider: claw 237 takes 150 at 2,936 (candidate at 2,935); the model's 150 had
           bit 5 and was refused. */
        for (int k = 0; k < T->nitem; k++) if (T->ci[k].on && (T->item[k].prof == 48 || T->item[k].box_mode == 0)
                                               && (!CH_SRODE_LINK || (T->item[k].feet_link && !T->item[k].on_pt))) {
            int j = ch_item_of_serial(T, T->item[k].on_id); if (j >= 0 && j != k) onm[j] |= 1ull << k; }
    for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) {
        T->ci[j].srode = T->ci[j].son != 0;   /* the item's own update sees last update's riders (their feet records) */
        T->ci[j].son = onm[j];
    } }
    /* loose coins, newest first; made this frame: from the next */
    /* (the other actors' shapes for the coins and the Bob-ombs are built once: their updates change nothing ch_shapes
       reads but the coins, by a death, which it reads on CH_LAST only, so then it is built again for each; speed only) */
#if CH_ONE_LIST
    {   ChShapes *SP = &SA; int built = 1;   /* (the list as the items and carriers left it: what ch_shapes(T, -1) gives now) */
#else
    {   ChShapes S, *SP = &S; int built = 0;
#endif
    for (int k = T->ncoin - 1; k >= 0; k--) if (T->coin_on[k] && T->coin_born[k] < t) { if (!built) { ch_shapes(T, SP, -1); built = 1; } CH_OPP(T, TL, opp_coin, k) ch_coin_update(T, k, &TL, SP); CH_BLOCK_EVENTS(T); }
    /* Bob-ombs, newest first */
    for (int i = CH_NBOB - 1; i >= 0; i--) if (T->bob_on[i] == 1) {
#ifndef CH_BOB_BUMP
        if (!built || t >= CH_FLIP)
#endif
        { ch_shapes(T, SP, -1); built = 1; }
        CH_OPP(T, TL, opp_bob, i) ch_bob_update(T, i, &TL, SP); CH_BLOCK_EVENTS(T); CH_TRACE(T, 3, i); }
    }
    /* pass 2: the claws' second halves */
    for (int k = 1; k >= 0; k--) if (T->claw_on[k]) {
        int kind = 0, idx = T->claw[k].hold ? ch_find(T, T->claw[k].held, &kind) : -1, ev; ClawItem v, *vp = 0;
        if (idx >= 0) { ch_view(T, kind, idx, &v); vp = &v; }
        ev = claw_post(&T->claw[k], vp);
        if ((ev & CLAW_EV_PUT) && idx >= 0) {
            if (kind == 0) { T->item[idx].x = T->claw[k].out_x; T->item[idx].y = T->claw[k].out_y; }
            else if (kind == 2) { T->coin[idx].x = T->claw[k].out_x; T->coin[idx].y = T->claw[k].out_y; }
            else bob_ev_claw_place_after(&T->bob[idx], T->claw[k].out_x, T->claw[k].out_y);   /* (a dead one too: its
                                                                   explosion box is where this leaves it) */
        }
        CH_TRACE(T, 4, k);
    }
    /* the hit phase */
    if (given) {
        h = *given;
#ifdef CH_HITCMP
        { ChHit h2; ch_hit_decide(T, &h2); CH_HITCMP(T, &h, &h2); }   /* (a checker's hook: the given decisions against hit.h's) */
#endif
    } else ch_hit_decide(T, &h);
    ch_hit_apply(T, &h);
    if (CH_PDUP) ch_pswitch_dup(T);
    for (int e = 0; e < CH_NBOB; e++) if (T->blast_n[e] > 0) T->blast_n[e]--;
    /* the items' places at the end of the frame: their +0x304 / their shapes' "before" in the next frame (a held item's
       shape is at the claw's first place while others meet it, and its "before" is where the claw's second half
       left it: seen, solid.md) */
    for (int j = 0; j < T->nitem; j++) if (T->ci[j].on) { T->ci[j].psx = T->ci[j].sx; T->ci[j].psy = T->ci[j].sy; T->ci[j].pspress = T->ci[j].spress;
        T->ci[j].sx = T->item[j].x; T->ci[j].sy = T->item[j].y; T->ci[j].spress = T->item[j].press; T->ci[j].upd_done = 0; T->ci[j].prank = T->rank_item[j]; }
    for (int k = 0; k < 2; k++) T->car_prank[k] = (uint8_t)T->rank_car[k];
    for (int k = 0; k < T->ncoin; k++) if (T->coin_on[k]) { T->coin_sx[k] = T->coin[k].x; T->coin_sy[k] = T->coin[k].y; }
    if (CH_LATE && t == CH_END && !T->gave) { T->res_end = cr_result(T->coins, T->dead, 0); T->dead_end = (uint8_t)T->dead; T->late = (uint8_t)ch_late_worth(T); }
    T->t++;
}
CH_FN int trial_done(const Trial *T) {
#if CH_HOPELESS
    if (T->hl_t) return 1;
#endif
    return T->t > CH_LAST || T->gave != 0 || (CH_LATE && T->t > CH_END && !T->late); }
CH_FN int trial_step(Trial *T, int n) {
#ifndef CH_STEP_PLAIN
    /* (2026-11-17) the GPU build of the plain loop below read T wrongly after ch_frame returned (compute-sanitizer:
       an invalid local read in trial_done, called from here, in mode=1's kernel; README). Keeping the pointer in a
       volatile local makes the generated code reload it from the frame. This is the default on every build, so the
       CPU and the GPU run the same source; -DCH_STEP_PLAIN gives the plain loop (the crashing control). */
    Trial *volatile T0 = T;
    for (; n > 0; n--) { if (trial_done(T0)) break; ch_frame(T0, 0); }
    return trial_done(T0);
#else
    for (; n > 0 && !trial_done(T); n--) ch_frame(T, 0);
    return trial_done(T);
#endif
}
CH_FN int trial_step_hit(Trial *T, const ChHit *h) { if (!trial_done(T)) ch_frame(T, h); return trial_done(T); }
/* the result word (crush.h cr_result): bits 0..12 the lit tiles freed, 13..15 the Bob-ombs counted, 16 the model gave up
   (before CH_END); (acc13, CH_LATE) bit 18: the count or the tiles include a death or knock-out after CH_END (a player
   must wait in the chamber for it), bit 19: the late part gave up, and the word is the one at CH_END; (CH_HOPELESS) bit 20:
   stopped early as hopeless, the word is the one at the stop */
#define CH_RES_LATE     0x40000u
#define CH_RES_LATE_GU  0x80000u
CH_FN uint32_t trial_result(const Trial *T) {
#if CH_HOPELESS
    if (T->hl_t) return cr_result(T->coins, T->dead, T->gave != 0) | CH_RES_STOP;   /* (CH_HOPELESS) stopped: the word then */
#endif
    if (CH_LATE && T->late) {
        if (T->gave) return T->res_end | CH_RES_LATE_GU;
        return cr_result(T->coins, T->dead, 0) | (T->dead != T->dead_end || (~T->coins & CR_LIT) != (T->res_end & CR_LIT) ? CH_RES_LATE : 0u);
    }
    return cr_result(T->coins, T->dead, T->gave != 0);
}
#endif
