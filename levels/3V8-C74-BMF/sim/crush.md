# The crush when the P-switch flips (exact; checked 2026-11-14)

## acc17 (2026-11-26): the crush query's tie, a held coin

- `CH_CRUSHQ_TIE` (chamber.h `ch_crush_tie`): main+0xe2d2e0 walks the cells x then y, main+0xe2d600 each cell's list
  from its head (tiles before actors' shapes), main+0xe2d920 keeps of records within 1.1920929e-07 the last visited
  (when their angle terms are equal: records of one kind). A coin tied with an actor's box is decided by which is
  visited last; other tied pairs are still refused (`CH_GU_CRUSHQ`). chamber.md "acc17" item 8.
- `CH_COIN_HELD_CRUSH`: a coin a claw holds is tested at the flip too (chamber.md "acc17" item 4).

Checked on 400 trials (`runs/crush_trace/`: the Bob-ombs' memory for updates 4,926..4,931, deaths from
`batch/crush.trials.jsonl`): 254 crushed and 1,451 spared, no error either way.

**Code.** The enemy update main+0x1290e30, after it has advanced the position and before its course-collision
query (0x12941e0), calls main+0xd853f0(actor+0x254 as float, the object at actor+0xd00, flag). That object (for a
Bob-omb at actor+0x2eb8, vtable main+0x28c5118) keeps copies of the P-switch state, the ON/OFF state and two more in
the low bits of its byte +0x20 and compares them with the world's (the block at `*(main+0x2bf8d58)`: P-switch at
+0x28, ON/OFF at +0x2a). On the update where one differs it tests the actor against the tiles that changed. If the
test hits, vtable +0x2e8 (0x128d330) makes the death record (kind from `*(actor+0x3f0)+0x920` = 5 for a Bob-omb,
cause 13) and calls the death function 0x128e8f0.

**The test** (0xd85830 for the geometry, the object's vtable slot 0 = 0x10bf6f0):

- The box is at `*(*(object+0x10)+0x248)`, for a Bob-omb actor+0x20a8: {bottom 3.0, top 8.0, half-width 7.9}. While
  the parachute is open the top is 14.9.
- A horizontal segment from x - 7.9 + 2.0 to x + 7.9 - 2.0 (so x - 5.9 .. x + 5.9) at height y + bottom is tested
  against the course (actor vtable +0x180 = 0x1077c40 -> 0xe2d2e0). No hit: the height goes up by 8, clamped to
  y + top, and the test is repeated; it stops after the clamped one. So the heights are y + 3 and y + 8 (y + 3,
  y + 11, y + 14.9 on the parachute). The segment is turned by the ground's slope if the actor stands on one (none
  here).
- A hit whose tile kind is 8 or 0x2b (a coin that just turned solid; a P-block) crushes when the P-switch state is
  what flipped.
- Not squashable (0x10bf7f0): flag +0x520 bit 10, +0x524 & 0x400010, +0x524 bit 25, or state (+0x400) 7, 11, 13 or
  14. Every Bob-omb in the 400 trials was in state 0, 12 or 16 and squashable.

**When and in what order.**

- The Bob-ombs see the flip one update after the switch is pressed. A death that the trial log gives as update 4,930
  happens in the update whose dump is labelled 4,931; the death position is the Bob-omb's position in that dump
  before collision (for a spared one, its position in the 4,931 dump).
- Bob-ombs are handled newest first (descending serial: 53 of 53 trials with several crushes list them that way).
- A crushed Bob-omb explodes at once: the coins within |dx| + |dy| <= 2 of the tile holding its centre
  (floor(x / 16), floor((y + 8) / 16)) are gone before the next Bob-omb is tested. So one Bob-omb's crush can spare
  another that sits on the same coin (13 such cases in the 400 trials).
- Explosions of Bob-ombs crushed earlier in the trial (by the machinery) have removed their coins the same way.

**The query, read in full (acc6, 2026-11-16).** main+0xd853f0 builds the segment with main+0xd85830 (as above),
moves both ends by -(+0x254) when that is negative and the version level *(main+0x2a692f8)+0x28 > 3, then per height
calls the actor's vtable +0x180 = main+0x1077c40 (a three-instruction thunk: x0 = actor+0x650, param 7 = 0, branch to
main+0x107a850; Ghidra decompiles it as a whole function by running into the next one) with mask 1. main+0x107a850
builds a query (ignore list: the actor's own collision shapes; filter object vtable main+0x28b8770, slot 1
main+0x107aa80: refuses kind 0xe, a shape with +0x269 bit 0, and the shape of the actor the mover holds in state 8)
and calls the course segment query main+0xe2d2e0(query, out, A, B, 1, tiles = 1, actors = 1): **tiles and actors'
shapes both**. In main+0xd853f0 the height crushes when the query hits and the nearest record (main+0xe2d920: least
squared distance from A; on a tie within 1.19e-07 an A-inside record (angle 0) replaces, a left-face record (angle
0x40000000) never does) has a zero low 30 bits of angle (no slope) and kind 8 or 0x2b; any other nearest record does
not stop the test, the next height is tried.

What decides the coin cases:
- **Cells.** main+0xe2d2e0 visits only the grid cells floor((min - 0.001) / 16) .. floor(max / 16) on each axis
  (machine code at main+0xe2d380..0xe2d400). A segment ending at 287.998 never visits column 18, so coin (18, 86)'s
  left face at 288 is not tested at all: 0000e80101 Bob-omb 225 (pre-query x 282.0983, B.x 287.998) is spared, though
  the face test alone (main+0x29a2a0 < 1e-5 squared) would have hit it.
- **A inside.** main+0xe2e2c0 first asks main+0xe312c0 with an output byte: A inside the closed box and more than 1e-5
  from every face is a hit at A; A inside but on a face (within 1e-5) goes on to the face tests and, if none hits, is a
  hit at A all the same. So A on a coin's right edge (A.x = 64.0 for a Bob-omb at x 69.9) is crushed.
- Together, for 16-px coin tiles at multiples of 16, this is the closed-interval test of `ch_crush_seg`, except for a
  height within 0.001 above a coin's top with the coin's left face inside the segment (a hit; modelled in
  `ch_crush_q`).
- **0204000008 is crushed in the game** (`runs/acc5c_trace`: Bob-omb 221 state 4, +0x524 0x11 at 4,931; its full-trial
  record `batch/acc5c.trials.jsonl` has the death at 4,930, (69.9, 1406.999)). The benchmark line said otherwise
  because it came from enum5's record of that input, which **stopped at 2,586** (the trial loop's early stop after
  225's death far from any lit tile): 358 lines of the first-5,000 set and 36 of the 3+ set are such records, and the
  benchmark compared the model's later deaths with nothing. acc6's `in*_e.txt` carry the record's end ("E <end>") and
  chamber_batch.c leaves out deaths after it.

For the simulator: on the crush update, for each living Bob-omb from the highest serial down, test the two segments
against the remaining coin tiles; on a hit count the death, mark the lit tiles among the removed coins as freed,
remove the coins. A win is five deaths in all and all 13 lit tiles freed.
