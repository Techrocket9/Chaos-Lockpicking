# The parachute Bob-omb (profile 136): rules found so far

## acc17 (2026-11-26)

- **State 16 runs the move up to the position step** (`BOB_HELD_CARRY`): main+0x1290e30 l. 92-264: `x += ground step +
  +0x320 (+ hit push + +0x324)` and the y parts come before `state != 0x10`; only step 6 (the speed part) is skipped in
  state 16. "The move ... Not in state 16" below is true of steps 4 to 8's speed part only.
- **The collision query in two halves** (`bob_collide_q0`, `bob_collide_q1`): the query, then the note blocks' touches;
  chamber.h puts the carrier's side throw between them (`CH_LAUNCH_FIRST`).
- **+0x658 bit 3** is set from the chosen feet record's kind (`SOLID_GNOTE`): 0x1b on a note block's own box or a note
  tile's box; `bob_note_box_touch_m` touches every note block box the final feet cast hit (`SOLID_NBOX_TOUCH`).
- **The block bump (attack 10) in states 12 and 16** [G] (`BOB_BUMP_S12`, `BOB_BUMP_S16`; chamber.h's touch test no
  longer asks for state 0). Read in full (decomp303): main+0x128f500, main+0x123bd20, main+0x123aca0; the handlers'
  vtables main+0x28bac80 (state 0), main+0x28ba190 (state 12), main+0x28b9b28 (state 16).
  - The block's attack main+0x138dc50 sets +0x2bc = 8 whatever the state (dump runs/acc17d16_trace, 00aa7a0240@111
    Bob-omb 222 at 4,931: 8 in state 12); the next update's prologue main+0x8d7c70 makes the hit request.
  - main+0x128f500: the reaction comes from main+0x128f790 (4 for attack 10 here). Only when the actor's +0x6a8 has the
    attack's bit is the CURRENT state's handler asked to map it (vtable +0x78: states 0 and 12 the same code, 4 becomes
    7 for a lit fuse; state 16's main+0x1047cd0 answers 8 = no hit). +0x6a8 gets its bits from a global mask
    (main+0x2bc66c8, not read) where a fuse is lit (main+0x10814d0, main+0x10817e0), so for an unlit Bob-omb nothing is
    asked. Reactions 4 and 7 go to main+0x123bd20 (returns at once for a knocked-out or dead actor; after the call below
    it only notifies and sounds) -> main+0x123aca0.
  - main+0x123aca0, reaction 4, attack 10 (not in the mask 0xb00000000f): main+0x128ea90, main+0x128f0a0,
    main+0x1290a30 (nothing here outside state 2); when the state is not 0 or 6 (and +0x532 bit 3 clear: taken as clear,
    not looked for): the state's vtable +0xb0 (state 12: main+0x1047d40, returns 1; state 16: main+0x1080140, moves a bit
    of the fuse component, +0x228 bit 1 -> bit 0, nothing else) and main+0x1298b90(actor, 0) = state 0; then the current
    state's hit, vtable +0x50: now state 0's main+0x1083d00, the bump as in state 0 (`bob_bump_hit`). At the end, with
    vy > 0: +0x524 &= ~0x180000, +0x658 &= ~0x1cf.
  - So an unlit Bob-omb in state 12 (thrown) or 16 (held by a claw, or let go and still in the air) goes to state 0 and
    is thrown like one in state 0. A held one leaves the hand: the claw's second half follows it on that update and the
    claw lets go on the next with the cooldown (the existing path for a thing knocked out of the hand).
  - **Not ported**: a LIT Bob-omb in state 12 or 16 (the answer depends on +0x6a8, i.e. on the unread global mask: with
    the bit, state 16 takes no hit and state 12's own hit main+0x10813f0 is a tail call of main+0x1298b90(actor, the
    hit's record): state 0 without the throw, its enter given a parameter, not read). The model leaves those alone.
  - Checked against live logs (to update 4,960, bitwise): state 12: 00aa7a0240@111 (4,932), 0601d00230@10 (4,933),
    00e9d20101@108, 35dad88090@88 (4,934), held-out 3a56700002@104, 15a5fc0000@100 (4,933), 1b86986100@100 (the knock-out
    at 4,933 the model made and the game did not); state 16: 174ad80000@108, held-out 3072b01600@104 (claw 237's Bob-omb
    at 4,932). The state-16 rule has no dump: read, and seen in the two live logs.

Work in progress (started 2026-11-14). `bob.h` is the model, `bob_check.c` the one-step / free-running checker,
the sine table from `claw_tables.h` (computed from its definition by `claw_tables_gen.py`, equal to the game's bit for bit; `bob_sintab.h`, copied from the game image, is no longer used: switched 2026-11-15, all checker counts unchanged). Offsets are into the v3.0.3 actor unless said otherwise ("main+" =
`main.elfless.bin`). Each rule is marked **[G]** general to the game's enemy / Bob-omb code or **[C]** specific to
this chamber, and *checked* (the checker agrees on the dumps), *seen* (in the dumps, not in the model) or *read*
(only read in the code).

## 2026-11-16, solid4 round: the stuck bit (+0x658 bit 38)

`bob_collide` [G, read: main+0xe19390 l. 86-90 and the stuck test, solid.md "solid4 round"]: when the last query set
core+0x2bc bit 8 (seen as +0x658 bit 38), the query starts from +0x304/+0x308 (px, py) instead of the moved place, and
the bit of this query (`SolidHit.stuck`, which already put the place back to (px, py)) goes into +0x658 bit 38. chamber.h
must do the same for `ey` / `qx` (Wanted there). Inert while solid.h's `SOLID_STUCK` is 0. No Bob-omb has the bit in the
dumps scanned (mach3cls, solid4b/f); items do.

## 2026-11-16, solid3 round, second part: the carried step is clamped to [-4, 4]

`bob_carry_after` [G, read in the machine code at main+0x1294420..0x1294454]: the kept sideways step +0x320 is
`v < -4 ? -4 : fmin(v, 4)` before the 0.1 decay (`fmov #4, fmov #-4, fmin, fcmp, fcsel mi`; Ghidra's decompile shows
only the -4 side). The model had clamped only below. Checked: 0104012001 Bob-omb 222 leaves spring 134 (moving 7.4 px
an update) at 2,536; at 2,537 the game moves vx + 3.9 (= 4 - 0.1), now the model too; that trial is exact to 4,930.
Rates (`simwork/solid3/x1` = f94f27c + this): 4730 / 2765 / 914 (94.6% / 92.2% / 91.4%), from 4730 / 2764 / 913; one
3+ and one 6-10 trial better, none worse; checkers identical, plain = zero-init. The decay step itself is the
actor's vtable +0x340 (taken as 0.1 by the model; not read).

## 2026-11-15, solid3 round (the collision worker)

`bob_ev_side_throw_q(b, dir)` [G, read]: the carrier-side throw made inside the Bob-omb's own query (chamber.h
`ch_side_launch`, which should call it instead of `bob_ev_side_throw`: `simwork/solid3/wanted_solid3_chamber.diff`).
main+0x1079e20 writes +0x658 after the query, so its "pushing a wall" bit 0x4000 (vx into the wall, or the wall on the
side faced, +0x26c) sees the facing the throw has just set; vx is not changed by the throw. The function re-derives
0x4000 from the wall bits with the new facing. Checked: 2441820200 Bob-omb 225 at 4,254 (+0x658 0x42000 as the game,
was 0x46000; then exact to 4,930). The hit-phase throw (outside the query) keeps `bob_ev_side_throw`. Not settled: the
throw's other writes (+0x658 &= ~0x1cf, vy = 2.4, carry = 0) against the flags and carry main+0x1079e20 /
main+0x12941e0 write after the query; with the throw after `bob_collide` the model applies them last.

## Where things stand (2026-11-14, six reference trials)

    cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/bob/bob_check levels/3V8-C74-BMF/sim/bob_check.c -lm
    extracted/levels/3V8-C74-BMF/simwork/bob/bob_check [-v N] [-a] [-s serial] <name> ...

Baseline of the checker as found on 2026-11-14 afternoon (it already used `solid.h`'s first model for solid actors;
"touching" = updates in which the game's Bob-omb touches a solid actor, included in the one-step count; "apart" =
held by a claw or an event without a rule; free-running = updates before the first difference, all five Bob-ombs):

| Trial | one-step | of these touching | apart | free-running |
|---|---|---|---|---|
| 0000000000 | 12205 / 12299 | 583 / 659 | 18 / 1061 | 3038 / 13360 |
| 0000000001 | 12155 / 12308 | 464 / 607 | 9 / 1052 | 2802 |
| 0000080000 | 12300 / 12381 | 588 / 635 | 18 / 979 | 2055 |
| 1001000041 | 11835 / 12026 | 657 / 817 | 0 / 1334 | 1758 |
| 0000441002 | 12607 / 12896 | 484 / 737 | 0 / 464 | 900 |
| 0110820000 | 12121 / 12358 | 805 / 995 | 18 / 1002 | 748 |

Latest (2026-11-15, end; the claw's places in the checker come from the game's core+0x308, see below):

| Trial | one-step | of these touching | claw / no-rule updates | free-running | Bob-ombs exact to 4930 |
|---|---|---|---|---|---|
| 0000000000 | 12298 / 12299 | 658 / 659 | 1061 / 1061 | 11549 / 13360 | 4 of 5 |
| 0000000001 | 12308 / 12308 | 607 / 607 | 1052 / 1052 | 13360 / 13360 | **5 of 5** |
| 0000080000 | 12379 / 12381 | 633 / 635 | 979 / 979 | 13007 | 4 of 5 |
| 1001000041 | 12026 / 12026 | 817 / 817 | 1334 / 1334 | 13360 | **5 of 5** |
| 0000441002 | 12894 / 12896 | 735 / 737 | 464 / 464 | 11245 | 4 of 5 |
| 0110820000 | 12357 / 12358 | 994 / 995 | 1002 / 1002 | 13038 | 4 of 5 |

26 of the 30 Bob-ombs are exact free-running to 4930. The four that are not, each at its first difference:
- 0000000000, 225, 3,120: rides a claw-held spring (ulps); needs the claw's first-pass place of the spring.
- 0000080000, 225, 4,578 and 0000441002, 222, 2,816: ride a P-switch / spring thrown into state 12 (an ulp in x):
  neither the side rule nor the parametric form fits all rides; the game's ride code is not found.
- 0110820000, 224, 4,609: the game's side cast runs 8 px higher (a feet hit "from inside", pushed 8 px up, that
  the model does not make; the shape is not identified).

In the checker the claw's first place (its update, before the Bob-omb's) is the game's core+0x308 less the
ride, its second place the dump's end position (also when the hit pass knocks the Bob-omb out of the hand); a
simulator gets both from claw.h. The mismatch list is `extracted/levels/3V8-C74-BMF/simwork/bob/last_check.txt`.

Free-running counts move up and down with small changes: one Bob-omb's early difference changes the note blocks
the others meet. `bob_check -v N` now also prints each Bob-omb's first free-running difference.

Note blocks: 0 frames wrong in all six (56112 each). (The older table, before solid.h, counted "with a solid
actor" apart: 11613 / 11640 and 1 / 1720 for 0000000000.)

So: the parachute descent, landing, walking, wall turns, note-block hops (with the blocks' own model), being thrown
by a carrier (given that it happens) and the thrown state are exact one step at a time, except for about 0.2% of the
updates, nearly all of them the update after leaving a solid actor or touching a wall face exactly. **Free-running no
Bob-omb is exact to 4,930 yet** (first difference between 2,470 and 2,955): every Bob-omb meets a claw's spring or a
carrier on the way down, and contact with solid actors is not in the model. In the check, what the hit pass does
(thrown by a carrier, touched by another enemy) is read from the dump, and so are note blocks set off by things the
checker does not step (10 to 19 a trial).

Not handled: CapBound and the other sub-states of state 12, the conditions under which the
hit pass throws or turns a Bob-omb, the squash before the switch, and the items under "Seen, not in the model yet".

## 2026-11-15, ride round (the collision worker)

- `bob_check.c` `BOXPREV_PLACE` (default 1): a P-switch box's previous place is the P-switch's place at the record
  before, whether its box was registered then or not (solid.md, top, item 3). bob.h's ride already went through
  `solid_box_ride` for boxes; chamber.h's Bob-omb update now calls `solid_ride` (the same).
- solid.h's two read rules (contact step with the ride; head cast from the start place, recast in the direction of the
  move) leave the 30 reference Bob-ombs and the squash dumps exactly as they were.

## 2026-11-16: the ride step is the game's (solid.md "Riding", main+0xe2c870)

`bob_step_solid` takes the ride from `solid_top_ride(top, b->gx, b->gy)` (the last feet hit point, kept in
`Bob.gx/gy`; bob_check fills them from the chosen feet record +0xc/+0x10). Settled: 0000000000 225 at 3,120 (claw-held
spring: no first-pass place needed), 0000080000 225 at 4,578 (P-switch thrown into state 12). Now **28 of 30**
Bob-ombs exact free-running to 4930 (all five in 0000000000, 0000000001, 0000080000, 1001000041); squash dump
0410000080 also gained one (4 of 5). Then the feet's search cells and the tie rule (solid.md "The grid cells",
"Ties between feet hits") settled 0000441002 222 at 4,801/4,802: 29 of 30. Then the pushed-through feet hit on a
box in the first vertical pass (solid.md) settled 0110820000 224 at 4,609: **30 of 30 Bob-ombs exact free-running to
4930 in all six reference trials** (squash dumps: 0410000080 4 of 5 and 0000100000 4 of 5, the rest as before).

## 2026-11-15 (the item worker now owns bob.*)

- `Bob.t2e0` (+0x2e0, last field): 25 / 15 after a P-switch bounced off it (`bob_ev_item_bounce`), down by one each
  update; bob_check compares it (exact). `bob_collide` sets solid.h's new `SolidSensors.flags` (0x6000000).
- Tried and not kept (both checkers worse): letting a rider registered at bounce age 13 be launched by its own touch
  at age 14 (`bob_block_touch_at`; the items 0000000001 229 at 2,700 and 0000441002 238 at 4,405 want it, the
  Bob-ombs lose 0000000001 and 0000080000); the side margin only after the same shape (Bob-omb 225 at 3,329 of
  0000000001 needs it after touching nothing: solid.h now uses the sensor's own move instead, which serves both).
- Counts unchanged: 26 of 30 Bob-ombs exact free-running in the six trials, squash dumps as before.

## Where things are

- Scratch: `extracted/levels/3V8-C74-BMF/simwork/bob/` (`chk.sh` builds and runs the checker; `tl.py`, `ev.py`,
  `near.py`, `fld.py`, `diff.py`, `subs.py`, `hops.py`, `blk.py`: small readers of the dumps; `vt.py` prints a
  vtable with the call counts of `fn136.txt`; `fl.py` prints float constants).
- Long dumps of the five Bob-ombs (the model's state lives beyond the first 0x1000 bytes):
  `extracted/levels/3V8-C74-BMF/runs/bobw_trace/<name>.mem`, made with
  `oracle.py bobw --dump 136 --len 0x4c00 --jobs 1 <names>` (0000000000 has 0x9800 bytes a record). The first
  0x1000 bytes are byte-identical to `ref_trace/` (trials are deterministic across boots, pointers included), so the
  checker takes the Bob-ombs from `bobw_trace` and every other actor from `ref_trace`.
  `runs/bobw36_trace/` (0000000000, 1001000041): the note-block bounce actors with 0x2000 bytes (their rider
  component is at actor+0x1988).
- Decompiled: `extracted/decomp303/` (Ghidra project `extracted/ghidra_quick303_bob`).

## Order inside a frame [G] (read in main+0xd5f1f0 and in item.md; consequences checked)

1. Actors update one after another: claws, note-block bounces (newest first), items and carriers from the lowest y
   to the highest, then **the Bob-ombs, newest (highest serial) first**. So a Bob-omb sees every other actor's
   solid shape, and what a note block did to it, **of the same update**.
2. Then a pass over pairs of actors that touch (the "hit pass"; main+0xda61e0 by the profile, not read). Its effects
   on a Bob-omb appear in the dump of update t with the Bob-omb's own move of update t already done and the new
   state not yet run: thrown by a carrier's side (state 12, +0x404 = 0), "touched another enemy" (+0x528 bit 27).
   Checked: a throw on the update a note block launched it keeps the launch's vy.

## The actor's parts [G]

The Bob-omb is the generic enemy class (vtable main+0x28baeb8). What makes it a Bob-omb is a set of state objects
inside the actor (0x12000 bytes; pointers at +0x440 + 8 * state id); each has its own sub-state machine at object+0x20
(current +0x28, updates in it +0x2c) whose sub-states call the object's virtual functions.

| State id (+0x400) | Object, vtable | Sub-states: enter / update / exit (vtable offsets) | Seen here |
|---|---|---|---|
| 0 | self+0x2ef0, 0x28bac80 | Fall 1 (0x118/0x120/0x128), Walk 2 (0x130/0x138/0x140), Turn 3 (0x148/0x150/0x158), Down, Revival, Damage | walking and hopping |
| 2 | self+0x3318, 0x28b4078 | PreOpen 1, Fall 2 | the parachute |
| 12 | self+0x42c0, 0x28ba190 | CapBound 1 (0x180/0x188/0x190), SideBound 2 (0x198/0x1a0/0x1a8), SpitOutBound 3, ShieldBound 4 | thrown |
| 16 | self+0x4898, 0x28b9b28 | Carried 1 (0x118/0x120/0x128), WaitInAir 2 (0x130/0x138/0x140) | held by a claw |

Only 0, 2, 12 and 16 occur before 4,930 in the six reference trials. Other parts: the state machine at +0x3f8
(+0x400 state, +0x404 updates in it, +0x408 previous state, +0x40c its count, +0x419 "changed this update"); the
collision object at self+0x1e30 (+0x650; sensors at self+0x2028, result flags at self+0x20f8, the step of what it
stands on at self+0x2ea4 / 0x2ea8, zero again by the end of the update); the hit component at self+0x1730 (+0x6b0;
hit boxes at self+0x1900 = x-8..x+8, y..y+16 and self+0x1d68 = x-16..x+16, y..y+32).

Never changing in the reference trials: +0x52c, +0x530, +0x534, +0x538, +0x32c, +0x330, +0x608, +0x544 are 0;
+0x25c, +0x260 (pitch, yaw) are 0; +0x58 = 0x6008040; +0x658 bit 31 (liquid) is never set.

## One update of a Bob-omb [G] (main+0x128acc0; `bob_step_pre`, the collision query, `bob_step_post`)

1. Timers go down by one when not zero: +0x53c (turn), +0xc3c, +0xc38 in 0x128acc0; +0x2e4, +0x2e0, +0x2bc in the actor
   base's prologue 0x8d7c70, which runs before it (read: "Function notes" below).
2. Hit component, first half (main+0x1207fd0; no effect seen).
3. main+0x1290e30:
   1. the state's update (main+0x8b9490 -> state vtable +0x30 -> the sub-state's update). A change of state calls
      the old state's exit and the new one's enter at once; the new state does not run this update and +0x404
      stays 0 (checked).
   2. the move (below);
   3. **the collision query main+0x12941e0** (-> 0x1079e20 -> 0xe19390). It is handed the actor after the move:
      x, y, vx (+0x23c), vy, the place before the move (+0x304/+0x308), +0x524, the old +0x658. It returns x, y,
      vy (0 on landing; 0 at a ceiling if it was > 0), +0x658 (the old value goes to +0x660), +0x668 (vy at
      landing), +0x66c (vy at a ceiling), the step of what it stands on (collision object +0x1074/+0x1078, used by
      the next update's move), and it makes the calls into note blocks (below). After the flags it forces
      +0x658 |= 7 when +0x524 bit 19 is set and |= 0xb when (+0x524 & 0x101000) == 0x100000, then runs the
      +0x320 rule ("Carried speed"). `bob_collide_simple()` is this query for the chamber's fixed tiles only.
   4. the state's post-collision hook (vtable +0x38; nothing for states 0 and 12);
   5. squash tests main+0xd827a0 (sideways) and main+0xd822a0 (up and down), then main+0x128f500 cause 0xd:
      ported as `solid_squash` (solid.md), checked;
   6. bookkeeping (0x1294a80, 0x1295280, 0x1295400), then the hit component's second half (main+0x1208390).

## The move [G] (main+0x1290e30; `bob_integrate`; checked except where said)

All float32, in this order:

1. If (+0x524 & 0x10080000) == 0x80000 (on a spring being pressed): if +0x658 bit 0 is clear the flag is dropped and
   the normal path runs; else `vy = max(vmax, min(vy, 0) - 0.1875); y += vy` and nothing else (seen, not checked).
2. `cx, cy` = the step of what it stands on (0 if +0x524 & 0x400010; cx 0 if & 0x280). If |cx| > 1.1920929e-07 and
   |cx + vx| <= that, cx -= 0.1 (or + 0.1 if +0x26c is 1 or 3) (read).
3. `dx = cx + 0`; if +0x320 != 0: dx += +0x320 unless +0x524 & 0x1400390 (then +0x320 = 0, +0x680 = 0).
   `y = cy + y; x = dx + x`. (A push from the hit component, +0x460/+0x464 with its +0x468 bit 0, and +0x324 are
   added here too; both 0 here; read.)
4. +0x274 moves towards +0x278 by |+0x284|, never past it; `vx = +0x274`.
5. If +0x528 bit 14 (set by a note-block launch): cleared when not `|vmax| / 4 < vy` (the vy before gravity).
6. `vy = max(vy + grav, vmax)` (+0x280, +0x27c: -0.1875 and -4; -0.01875 and -0.4 under the parachute).
7. If +0x524 bit 12 is clear and (+0x658 bit 3 or +0x524 bit 20) (held on a note block): once more
   `vy = max(vmax, min(vy, 0) - 0.1875)`.
8. `y = vy + y; x = vx + x`. Not in state 16.

## State 2: the parachute [G] (main+0x1058540, ported instruction for instruction; checked on all 8,353 updates)

State object fields: +0x74 swing phase (u32 angle, 2^32 = one turn), +0x78 phase speed in degrees a update (2.5;
doubled while against a wall, halved back when the swing reverses), +0x7c the swing's centre, +0x80 last swing
value, +0x84 last swing delta, +0x8c flags (bit 1 = against a wall).

Each update, before the move:

1. If +0x658 bit 24 clear and +0x528 bit 2 clear: +0x528 |= 4.
2. `mask` = 0x2000 if +0x274 >= 0 else 0x1000. If +0x658 & mask and not +0x660 & mask and not flag bit 1:
   speed += speed, flag bit 1 set.
3. `phase += (int)(speed * 2147483648.0f / 180.0f)`; `swing = centre + sin(phase) * 24.0f`;
   `delta = swing - last; last = swing`. With flag bit 1: if `delta * lastdelta <= 0` the flag is cleared and
   speed *= 0.5, else the delta used is 0. `lastdelta = delta; +0x274 = delta used`.
4. Roll: `target = (int)(sin(phase) * 15.0f * 2147483648.0f / 180.0f)`, `d = target - roll (+0x264)`. The body, hanging
   30 px under its pivot (0 px with flag bit 1), turns by `d`: x and y move by the difference; the exact order of
   operations (with the fused multiply-adds of the NEON code) is in `bob_para_exec()`. Then `roll += d`.
5. Ends when +0x658 bit 0 is set (landed), or +0x660 had bit 3 or bit 2 and +0x658 has not, or (acc7) s2+0x8c bit 2
   is set: state 0. Bit 2 is written by the post-collision hook main+0x10581a0 (vtable +0x38) after every query: set when
   +0xcfc bit 24 (a note-block launch in this update, main+0x1290900; cleared after the update by main+0x128b250) is set
   and neither end condition on +0x660 holds, else cleared (`bob_state_hook`; 0210408001 221 at 2,832). Exit: roll = 0,
   gravity -0.1875, limit -4, +0x274 = 0, +0x528 bit 2 and +0x520 bit 28 cleared. So on the update after touching
   down the swing still moves x once (+0.34 on update 2,832 of the plain trial), then the walk state starts.

sin/cos: the game's 256-entry table at main+0x23385b8 (`claw_tables.h`'s `claw_sin_tbl`, equal bit for bit), `value = base + slope * (float)(angle &
0xffffff) * 2^-24`. Side sensors reach y+3..y+14.9 under the parachute, y+3..y+8 after.

## State 0: walking [G] (checked)

- Enter (0x10837e0, the plain case): +0x528 |= 0x2000000; sub-state Walk if +0x658 bit 0, else Fall. Exit
  (0x1050ab0): that bit cleared.
- Walk (0x1050c60): `+0x274 = 0.5 * dir`, `+0x278 = 4 * dir`, limit -4, gravity -0.1875, `+0x284 = 0` (dir = +1 if
  +0x26c == 0, -1 if 1). Then, if +0x658 bit 14 (pushing a wall) or +0x528 bit 27 (touched another enemy): Turn.
- **Fall (0x1050b90, read and ported 2026-11-16):** |+0x274| capped at 0.5 (then 0.5 * dir), gravity -0.1875,
  limit -4, +0x284 = 0, +0x278 untouched; to Walk only when +0x658 bit 0 (landed). The model had used Turn's update,
  which returned to Walk at once, so a Bob-omb let go by a claw in the air walked one update early (cls3d 2201000080
  and 1001004101, Bob-omb 224 at 3,285 / 3,951).
- Turn enter (0x1050d50): +0x26c ^= 1, +0x53c = 8, +0x540 = 0, +0x284 = 0.
- Fall / Turn update (0x1050d80 -> 0x1047e10): `+0x274 = |+0x274| * dir` (0 if +0x540 == 1), +0x278 = 4 * dir;
  if +0x540 == 0 and +0x528 bit 27: +0x540 = 1; back to Walk when the model's animation call (vtable +0x208, taken
  as true) and +0x53c == 0. (Fall: see above.)
- +0x528 bit 27 lasts one update: set by the hit callbacks (main+0x11ff860), cleared with bits 28..30 by
  main+0x128b250(actor, 2) after the update (read; `bob_step_post` clears it).

## State 12, SideBound: thrown by a carrier [G] (enter 0x1052180, update 0x1052380, end 0x1051c90; checked)

Enter (`bob_ev_side_throw`; called by the carrier, main+0x13db8f0 -> the enemy's 0x128c9f0): +0x2e4 = 2,
+0x658 |= 0x40000 (thrown left) or 0x80000, +0xc38 = 4, +0x320 = 0, +0x680 = 0, +0x520 bit 28 cleared; state 12;
+0x26c = the direction; `+0x278 = 1.5 * dir; +0x274 = 3 * dir`; if +0xc3c != 0 (thrown again within 5 updates):
`+0x274 = 0.1 * dir; +0x278 = 3 * dir`, state flag 4; +0xc3c = 5; if `vy < 2.4`: vy = 2.4, +0x524 bits 19, 20 and
+0x658 bits 0..3, 6..8 cleared; +0x524 |= 8; state +0x6c = 15.0. (The carrier refuses when the enemy's +0x2e4 != 0,
when it threw the same one lately (ten slots with timers at carrier+0x16c0..), or when the enemy's 0x128cae0 says
no: among others +0xc38 > 0 while moving away.)

Update: state flag 1 is set once +0x658 bit 0 is seen. Then
1. it ends (state 0) when +0x658 bit 0 and |+0x274| < 0.5, or +0x528 bit 19;
2. on the ground ((+0x658 & 0xd) == 1, vy <= 0): `+0x274 *= 0.8` (0 if below 0.0625); if +0x668 < 0:
   `vy = -0.5 * (+0x668)` if that is at least 0.1875, else 0;
3. pushing a wall (+0x658 bit 14, `+0x274 * vx > 0`, |+0x274| > 0.3): +0x26c ^= 1,
   `+0x274 = |+0x274| * 0.75 * dir` (1.0 with flag 4), `+0x278 = -(+0x278)`;
4. `+0x278 = dir * 1.5` (3 with flag 4; 0.3 once flag 1 is set, which also clears flag 4); flag 4 ends when
   |+0x274| reaches |+0x278|; `+0x284` = 0.07 while |+0x274| > 2, 0.05 while > 1, else 0 (0.5 with flag 4).
Exit (0x1081980): +0x284 = 0, gravity -0.1875, +0x524 bits 3 and 4 cleared.

**A carrier side's throw inside the query (acc8).** The side launch (chamber.h `ch_side_launch`, the wall callback
main+0x137ffa0 -> main+0x13db8f0 at the end of the side sweep) happens inside main+0x1079e20's step 1, so the flags and
vy of steps 3..5 come after it: the ground step needs vy <= 0 (the throw's 2.4 skips it), the ceiling sets +0x66c = 2.4
and **vy = 0**, and the wall's 0x4000 reads the new facing. The model ran the throw after all of main+0x1079e20 (and patched
0x4000 afterwards); bob.h now splits `bob_collide` into `bob_collide_q` (the query and the note blocks inside it) and
`bob_collide_post`, and chamber.h throws between them. 04620a4230 Bob-omb 221 at 4,084 and 02282100c0 225 at 4,662
(thrown off carrier 258's right face with the head under the one-way ceiling: game vy 0), 0008910860 and 1ca0400220
(221 at 2,809 / 2,753: the 0.5 px kind, a throw off a carrier's left face at the update before) exact.

CapBound (sub-state 1, enter 0x10814d0 after 0x1051700 set `+0x274 = (1.0 or 1.5, + |other's vx| / 2) * dir` and
`vy = 2 or 3 + other's vy / 2`): seen (vy 3.075, 4.375 after a claw's spring), read, **not in the model**.

## The bump from a breaking coin block (acc12, 2026-11-16: `bob_bump_hit`, `bob_down_exec`, `BOB_BUMP`)

After the flip, an explosion's breaking coin block (chamber.md "acc10 round") bumps a Bob-omb whose feet touch it: the
block's bump attack main+0x138dc50 writes +0x2bc = 8 and +0x2c0 = (actor centre x < block centre x); the next frame
calc main+0x8d7c70 writes 7 and calls vtable +0x140 = main+0x128c510 -> hit request attack 10 (main+0x128f500) -> the
Basic handler's hit main+0x1083d00: facing +0x2c0, speed sign * 1.5, vy 3.0, acc 0, kind 1, Down (sub-state 4; enter
main+0x1084420: the fuse lit, gravity -0.1875, +0x278 0, +0x53c 0, +0x528 bit 21). Down's exec main+0x1084680 for kind 1:
+0x278 = min(|speed|, 0.5) * sign (0 on the ground), acc 0, a landing halves the speed and bounces -0.5 * land vy, a
ceiling bounce -0.85 * +0x66c, a wall hit turns it (|speed| > 0.3), at rest kind 0. Read (not yet checked instruction by
instruction). Checked on 18c0026110 (coordinator's candidate): Bob-omb 222 bumped at 4,934 (vx 1.5, vy 2.8125), every
actor exact to 4,952, and it escapes the blast box of 221 (the model without the bump had it knocked out at 4,942).
Not modelled: the fuse's explosion (about 238 updates later, past CH_END), a bump in another state than 0 (parachute,
thrown, held: the hit goes to that state's handler, not read), the handler's +0x2c count.

## Note blocks [G] (`BobBlocks`, `bob_blocks_frame`, `bob_block_touch`, `bob_note_hold/launch/release`; checked)

The fixed tile stays solid all the time. What bounces is a bounce actor (profile 36) made for each note-block
tile under the feet sensor of something that lands on the tile at rest (both ends of the sensor count; left tile
first). Timeline of one actor, a = updates since it was made (or set off again):

| a | actor state (+0x478) | its place | |
|---|---|---|---|
| 0 | 0 (just made) or 2 (set off again) | at rest | the lander itself is not held |
| 1 | 2 | at rest | whatever stands on it now is registered and held |
| 2..13 | 2 | below (-3.66 .. -12.36 .. -1.68) | only the fixed tile is touched |
| 14..16 | 5 | at rest | a touch sets it off again (a = 0 on that update) |
| 17 | 0 | at rest | the actor ends; a landing on this update makes a new one |

Rider component (actor+0x1988; main+0x13955d0 once per update of the actor, a = 1..13 and 15..17):
phase 0 until the block moves up (a >= 8), then 1, then 2 with a countdown of 3, then 3 in the last state;
riders registered on the previous update and not on this one are launched (not in phase 3); riders registered on
this update are launched when phase is 1, 3, or 2 with the countdown not 0; each rider once per bounce. A touch
while the actor is at rest (main+0x138ceb0 case 0x10 -> 0x1396470) registers the rider and, unless it was
registered the update before or already launched, holds it. Setting off again (0x138d6b0) first runs one pass in
the last state (which launches the riders registered this update), then clears the component.

On the enemy / item: hold (vtable +0x1f0 = 0x128cd40): unless (+0x524 & 0x401000) == 0x1000, +0x524 |= 0x100000 and
+0x658 |= 0xb. Launch (+0x1f8 = 0x1290900): if +0x658 bit 3 is clear only +0x524 bit 20 is cleared; else +0x524 bits
19, 20 cleared, +0x2bc = 5, +0x658 bits 0..3, 6..8 cleared, `vy = 5.7`, +0x528 |= 0x4000. Let go (+0x200):
+0x524 bit 20 cleared.

The usual hop: land on update n (+0x658 = 1); n+1 held (+0x658 = 0xb, +0x524 bit 20); n+2 the block has gone down,
the flag keeps it "on the ground" at y = 1344; n+3 launched before its own update: vy = 5.7 - 0.1875. 64 updates a hop.

**2026-11-16, the relaunch at a = 14 (checked; partly read):** at a = 14 the actor changes to its last state without
a launching pass, but the model now moves that update's rider list into the previous one there (`bob_blocks_frame`).
So a rider registered at a = 13 that touches again at a = 14 is not held again (main+0x1396470 returns when the rider
is in the previous list +0x270; read) and is launched by the set-off's pass, which, its +0x658 bit 3 being clear
during the query, only clears +0x524 bit 20 (main+0x1290900; read). This replaces the old exception "a rider
registered the update before is not launched" (0000000001, 223, 3,583: still exact) and settles items 229 at 2,700
(0000000001) and 238 at 4,405 (0000441002). How the game's list moves at a = 14 (the bounce actor's state change,
main+0x1395510 / 0x13955d0) is **not read**. Tried and rejected: "a touch at a = 14..16 never registers or holds"
(every hop broke: a new lander in state 5 is held).

**2026-11-16, a second rider in the frame a block is made (checked; the reason not read):** when an earlier actor's
touch made the bounce actor in this frame (a = 0, freshly made, not set off again), a later rider touching it is held
(+0x1f0) but **not registered** in its lists. Registered, a rider standing on two such blocks was launched at a = 2 by
the one it had left; the game launches it at a = 3 from the one it still stands on (cls40 0202000008 Bob-omb 222 at
2,933 after 224 made tiles 8 and 9; 0000082020 224 at 3,688; 0110000020 222 at 3,562). After a set-off again (a touch
at a = 14..16 earlier in the frame) the rider is registered and held as before (cls3d 1001004101 222 at 3,859, launched
at a = 2). `BobBlock.maker` says which (nonzero = made); the checkers' syncs from the dump set it. Perhaps a fresh
actor's rider component is not live before its first update; not read.

## Carried speed [G] (main+0x12941e0 after the flags; `bob_carry_after`; decay checked, the start is solid.h's)

On leaving a solid actor it stood on, +0x320 = that actor's sideways step. Each update: if |+0x320| > 1 it moves 0.1
towards 1 or -1 (a count at +0x680 can delay this); +0x67c = the value; it is zeroed when there is a wall on that
side, or on the ground. The move adds +0x320 to x.

## The course as the Bob-omb meets it [C] (checked through `bob_collide_simple`; constants in one block of bob.h)

- Floor: only y = 1344 (the note blocks' top, tiles x 3..23). Walls: x is clamped to 55.9 (= 48 + 7.9) and 376.1
  (= 384 - 7.9) on every row 84..97; the wall flag (+0x658 0x1000 / 0x2000, and 0x4000 when vx points into it) is
  also set when the sensor only touches the face (x exactly 376.1; **the simple query misses that**). The one-way
  column at tile x 4 does not stop a Bob-omb moving sideways. Ceiling: y is clamped to 1552.1 (= 1568 - 15.9) when
  coming from below, +0x658 = 0x3000000.
- Sensors [G] (collision object +0x1f8..): right (x + 7.9, y + 3 .. y + 8), left (x - 7.9, same), head (y + 15.9),
  feet (x - 4 .. x + 4 at y).

## State 16: held by a claw [G] (read: 0x1055290, 0x1055610, 0x10556a0, 0x1055770, 0x10557b0, 0x10557e0;
## checked: the claw updates of the six trials went from 0..18 / ~1000 exact to 1056/1061, 1050/1052, 978/979,
## 1328/1334, 462/464, 997/1002)

State object at actor+0x4898 (vtable 0x28b9b28), sub-states Carried 1 (0x118/0x120/0x128 = 0x1055610 /
0x10556a0 / 0x1055770) and WaitInAir 2 (0x130/0x138/0x140 = 0x10557b0 / 0x10557e0 / 0x1055820).

- **Take** (in the claw's update, before the Bob-omb's): state 16 at once (old state's exit), Carried's enter:
  +0x284 = 0, +0x274 = 0, vy = 0, +0x524 |= 0x100. The Bob-omb's own update then runs Carried in the same frame
  (+0x404 = 1 and the sub-state count 1 on the take's update). vx keeps its last value: there is no move in state 16.
- **While held**: the claw writes x, y = hand + (0, -21) in its update and again in its second half (claw.md). The
  Bob-omb's update: Carried does nothing while carried; no move of its own; the collision query runs from where the
  claw put it (it lands on carrier tops while being lowered: +0x658 = 0x103), the ride step applies.
  `Bob.ox/oy` keep +0x304/+0x308 (its own last place) apart from the claw's writes.
- **Let go** (the claw's 0x10beb20): touching nothing ((+0x658 & 0xc000c) == 0, +0x528 bit 19 and +0x52c &
  0x500000 clear): it stays in state 16 and Carried, on the Bob-omb's update, changes to WaitInAir (Carried's exit:
  +0x320 = 0, +0x324 = 0, +0x524 &= ~0x100; WaitInAir's enter: +0x284, +0x274, vy = 0, timer s16+0x68 = 10; the new
  sub-state does not run, its count is 0). Touching something (on a spring: +0x524 0x80000, on a note block
  0x100000): state 0 at once in the claw's update, so the walk runs in the same frame.
- **WaitInAir** (0x10557e0): `c = timer; if c: timer = c - 1`; stays while c is neither 0 nor 1 and (+0x658 & 0xc)
  == 0 and +0x528 bit 19 is clear; else state 0 (no execute that update, vx = spd = 0). No gravity; the ride
  step moves it with a carrier under it (seen: y + 1.5 a update for 10 updates). The other targets of the change
  (2 if +0x520 bit 28, 1 if bit 25, 0x11 / 6 under player conditions) are not seen.
- Knocked out of the claw by a carrier's side: the hit pass's throw (state 12) from state 16; Carried's exit runs.
- In `bob.h`: `bob_ev_claw_take`, `bob_ev_claw_place`, `bob_ev_claw_release`, `bob_held_exec`. In the checker the
  claw's places come from the dump: the first one from the game's core+0x308 less the ride, the second-half one
  from the dump's position (the claw part computes the real ones). Remaining claw mismatches: f658 / land_vy on
  a few updates where a held Bob-omb meets a spring top (pressed spring flags) and two take frames.

## A spring's calls into the Bob-omb [G] (read: main+0x128c920, 0x128c950, 0x128c9d0; applied in the checker
## from the dump's flag changes, so the effect is checked, the spring's decision is the item part's)

- Hold, enemy vtable +0x1c0 = main+0x128c920: `+0x524 |= 0x80000; +0x658 |= 7; +0x688 = 30`. From then on the move
  takes the "pressed" path (`vy = max(vmax, min(vy, 0) - 0.1875); y += vy`, no sideways move) and the rider follows
  the spring's top before it (solid.md, "Riding").
- Launch, +0x1c8 = main+0x128c950, only if +0x524 bit 19: `vy = *(*(actor+0x3f0) + 0xd10)` (5.5; +0xd30 if +0x520
  bit 25), +0x524 bits 19, 20 cleared, +0x528 |= 0x4000, +0x658 &= ~0x1cf, +0x660 |= 7, +0xcfc |= 0x200000.
- Let go, +0x1d8 = main+0x128c9d0: +0x524 bits 19, 20 cleared, +0x658 &= ~0x1cf.
- The spring (main+0x13b8430, its rider list at spring+0x16e0.., count +0x16d0) calls +0x1c8 when the rider is above
  the spring's y, else +0x1d8; when it holds a rider is not read (the hold comes before the Bob-omb's update of the
  same frame: seen).
- `bob_ev_spring_hold` does not keep +0x688 (not compared).

## Seen, not in the model yet

- (Settled) A spring that is already pressed (flying in state 12 with press 4) holds and launches a Bob-omb that
  lands on it within its one update (+0x1c0 then +0x1c8), so the dumps never show +0x524 bit 19: applying hold
  then launch before the Bob-omb's update is exact (0000000001 / 0000441002, Bob-omb 223, 2,779). When the spring
  does this is the item part's.
- (Settled) Riding a P-switch that slides: the step is taken from the segment's end on the rider's side (solid.md).
- The carrier's side shapes (solid.md) are not in solid.h: a Bob-omb beside a carrier is not stopped by it.
- The P-switch box's registration: the checker takes it from the dump (in step with the P-switch); the rule is
  the item part's.
- The squash itself is predicted (`b->squash`, solid.md "The squash before the switch": 5 of 5 dumped deaths, death
  places exact), but the death is not modelled: the caller must count it, explode the Bob-omb (crush.md: coins
  within |dx| + |dy| <= 2 of floor(x / 16), floor((y + 8) / 16)) and kill the Bob-ombs caught in the explosion
  (seen on the same update; the explosion's reach for other actors is not read).

## Ride and move, settled (2026-11-15)

- The ride is applied before the move in every state, as its own addition (`x = cx + x; y = cy + y`); the move's
  own "step of what it stands on" (collision object +0x1074/+0x1078) is 0 here, so its rule "step cancelled by
  vx: step -= 0.1" never applies (0000000000, Bob-omb 223, 2,922 showed the game not applying it).
- The checker no longer reads a spring's let-go from the dump when the same update's hit pass threw the Bob-omb
  (the throw clears +0x524 bits 19 and 20 itself).
- Note blocks, two more cases (checked): (1) while the block is below its place (a = 2..13) the feet still meet
  the bounce actor's top (its y per a in `BOB_BOUNCE_Y`, top = y + 16) when the feet's ray ends at or below it: the
  lander is registered and held as on a block at rest (`bob_block_touch_at`; `bob_block_touch`, used by item.h,
  keeps the old behaviour). (2) An item standing on a block can set it off again in its own update, before the
  Bob-ombs': the checker now applies such a set-off from the dump before stepping the Bob-ombs (an item on the
  tile in the dump at t - 1 or t). The item part has to produce it in a simulator.
- A rider that was registered at the last update (in `cur` or `prev`: at a = 14 no pass has run to move cur into
  prev) is not launched by the set-off pass of its own touch; only a new lander is (checked: 0000000001 and
  0000080000, Bob-omb 223 on 3,583 / 3,317, after being held at a = 13).
- The move's "pressed on a spring" path runs in every state, also while held by a claw (it comes first in
  main+0x1290e30); the rest of the move does not run in state 16 (checked: held Bob-ombs lowered onto a spring).
- `bob_ev_claw_place_after`: the claw's second half also sets the saved previous place (+0x304 of the next
  update).
- Ceiling flags: +0x658 0x1000000 for any ceiling, 0x2000000 only for the one-way ceiling tiles; next to a wall
  the game reports the wall's shape and no one-way flag (model [C], `SOLID_CEIL_OW`; 1001000041, 222, 2,840).
- The checker reads a spring's launch from the dump also when the hit pass throws the Bob-omb in the same update.
- While held, the move's carried-speed check still runs: +0x320 is zeroed when +0x524 & 0x1400390 (the take sets
  bit 8), so +0x67c is 0 on the take (1001000041, 224, 3,100).

## The claw's let-go after a carrier's throw (2026-11-16, chamber)

`bob_ev_claw_release` now does nothing when the Bob-omb is no longer in state 16: a carrier threw it out of the claw's
hand in the hit phase (state 12, +0x658 0x40000/0x80000), and the claw's let-go on its next update leaves it thrown in
the game (0000000001 222 and 0000441002 221 at 4,317 kept vx 3.0 decaying by 0.07). Before, the throw's +0x658 bits
made the let-go change it to state 0. bob_check unchanged on the six trials (it takes the claw's side from the dump).

## Function notes: the enemy base, its states, its collision object, the actor base (read in full, one by one)

The inventory (`sim/functions.tsv`) has the status of each; this section says what each function takes, writes and
branches on. **[G]** marks rules of the enemy base that hold for every enemy and item built on it (the springs and
P-switches use the same base: the item worker can take these as read); the rest is the Bob-omb's. "Never here" means
the condition does not occur in the dumps of the six reference trials before 4,930 (flag words over all Bob-omb
updates, `simwork/enemy/flags.py`: +0x520 only bits 0, 3, 4, 10, 12, 28; +0x524 only 0, 3, 4, 8, 19, 20; +0x528 only
2, 14, 25, 27; +0x52c only bit 1; +0x530 bit 14 and +0x520 bits 0, 10, 12 only in state 4 (dead, after 4,930); +0x534,
+0x608, +0x32c, +0x330, +0x65c, +0xc40 always 0; +0x684 and +0xcf0 always -1; +0xcfc only bits 0, 1). The course is
SMW style, ghost house theme, day (the area's theme +0x28 = 5, night +0x2c = 0). Two globals gate many branches:
`*(*(main+0x2c57d58)+0x30)+0x1c` is the game style (4 = 3D World: never here), and `*(main+0x2a692f8)+0x28` is a
level that grows with the game version (branches test < 1, < 2, < 3, < 4): here it is at least 3, because the note
block's rider countdown starts at 3 (main+0x13955d0 sets 4 below 3), which the checkers confirm.

### Order of one enemy update [G] (0x128a2d0, the enemy's execute; then 0x8d7c70, then 0x128acc0)

0x128a2d0 (not in the inventory: the function-entry profile starts inside it):
1. the ride step's clamps: +0x524 bit 9 -> +0x254 = 0, and +0x258 = max(+0x258, 0) unless +0x524 & 0x180000;
   bit 7 -> +0x254 = 0; (+0x524 & 0x1a0000) == 0x20000 -> +0x258 = max(+0x258, 0). Never here (+0x524 bits 7, 9, 17).
   Then +0x674/+0x678 = +0x254/+0x258.
2. a player-related check of +0x534 bit 27 (presentation).
3. **0x8d7c70, the actor base's update prologue** (read; also not in the profile): +0x304/+0x308/+0x30c = the
   position copy +0x310.. (so "the place before this update" is the place the last update ended with, as the model's
   ox/oy); **x += +0x254, y += +0x258: the ride step** (`bob_step_pre` adds the ride first, before the state's
   execute, since acc15 (`BOB_RIDE_PROLOGUE`; it used to add it after the state switch, which shows in the last place
   when the parachute state's execute moves the Bob-omb on a ground that rides); the values come from the
   solid part, solid.md "Riding"); in 3D World a vcall; vtable +0x138 (enemy 0x128c470: +0x324 decays towards 0 by
   max(|v| * +0x518, +0x51c), 2 when |v| >= 4; +0x324 is always 0 here); then the timers: **+0x2bc** (if 8: set to 7 and
   vtable +0x140; else down by one), **+0x2e0** down by one, **+0x2e4** down by one, each only when not 0. This is
   where the model's `t2bc`, `t2e0`, `t2e4` count down (no longer "not read").
4. vtable +0x48 = **0x128acc0** (below).

0x128acc0 [G] (read in full):
1. if +0x6e8 (a sub-object, null for the Bob-omb) ...: copies its flag bits into +0x530 bits 1..7. Never here.
2. +0xc48 object (null here) -> 0x1129460.
3. a check against the player (lRam2a72330 +0x108, or version level > 1 and +0xcf8) with vtable +0x410 -> 0x128f500 cause 0xb
   (killed by something the player did): not in this chamber (no player).
4. 0x11d97d0(model) (animation; presentation).
5. **timers down by one when not zero: +0x53c, +0xc38, +0xc3c, +0xbdc, +0x688, +0x68c, +0x5ec, +0xbe4, +0x694**, and
   +0xb44 when the version level > 2. (+0x688: the spring's 30; not kept by the model, read only by the water branch.)
6. the hit component's first half: vtable slot 0 of +0x6b0 (0x1207fd0; the hit worker's part).
7. if (+0x32c != 0 and (u8)(+0x330 + 1) > 1) or +0x52c & 0x500000 or state 13 or +0x534 bit 28: no move this update
   (only the hit component's last copy below). Never here.
8. **0x1290e30**, the move and collision (below); then the +0xc48 object again (null).
9. +0x6e8 object: its flags and the position copies (null here).

0x128a2d0 continued (after 0x8d7c70; read): +0xcfc bit 3 (snap to a pipe/door edge), bit 14 (0x1294090), bit 5 (a
squash-like kill check): +0xcfc only has bits 0, 1 here, never. Then **0x1079d00 (collision object, end of the
pre-update)**: if colobj+0x107c bit 0 is clear: colobj+0x1074/+0x1078 (the step the move reads) = 0, +0x524 bits 19,
20 cleared, done; else colobj+0x1080 counter rules (+0x520 & 0x1802000, never here), +0x1074/+0x1078 = core+0x310/0x314,
zeroed if +0x524 & 0x280, and bits of +0x524 cleared by bits 22, 12, 28; then +0x107c bit 0 cleared. So the step the
move reads is the one this function copied, and only when +0x107c bit 0 was set (by the collision query of the last
update: who sets it is the solid part's; the dumps show +0x2ea4/+0x2ea8 = 0, bob.md "Ride and move"). Then the
+0x4e4 path (a profile field; 0 for the Bob-omb: never), +0xcb8 down by one (0 here), +0x52c bit 17 clear: +0xcfc |=
4, +0xcfc bit 27 cleared, +0x528 bit 19 cleared; the +0x3a0 object's flag can set +0x528 bit 19 (none here). Returns 1
and the execute (0x128acc0) runs.

### 0x1290e30, the move and collision [G] (read to the end; 2,038 lines of pseudo-C)

Every branch, in order, with whether the chamber reaches it (R = reached and in the model, U = unreachable here, with
the reason; P = presentation only):

1. +0x4e8 object's +0x20 (null for the Bob-omb: U). **The state machine's execute 0x8b9490(+0x3f8)** (R:
   `bob_step_pre`'s switch). +0xcfd bit 6 -> 0x1294090 (U: +0xcfc bits 0, 1 only).
2. **Pressed on a spring**, (+0x524 & 0x10080000) == 0x80000 (R): with +0x658 bit 0 clear the flag is dropped and
   the normal path runs; else `if vy > 0: vy = 0` (stored), `vy = max(vmax, vy - 0.1875)`, `y += vy`, then only
   the +0x529 bit 3 water clamp (U) and the post-move part (step 9 on). (`bob_integrate`.)
3. The normal path needs +0x530 bit 14 clear (set only in state 4), +0x608 < 1 (always 0) and +0x32c == 0: R. Then
   0x1296290 (state 14 only: returns 0, R). Else (U) only +0x684 = -1 and the water clamp.
4. Step of what it stands on, colobj+0x1074/+0x1078 (0 if +0x524 & 0x400010; x part 0 if & 0x280). If |cx| > 2^-23:
   with the vx scaled by |cos| of the feet record's angle (on a slope, +0x524 & 0x26000 == 0, on the ground) or of
   the head record (+0x524 bit 15 with a ceiling: U), if |cx + vx'| <= 2^-23 then cx -= -0.1 (dir 1 or 3) or 0.1.
   R as written in `bob_integrate` (cx = cy = 0 here: 0x1079d00 left them 0).
5. `dx = cx + 0`; +0x320 added unless +0x524 & 0x1400390 (then +0x320 = +0x680 = 0) (R). The hit component's push,
   +0x6b0 -> +0x460/+0x464 when its +0x468 bit 0 (R, always 0 here: the zero vector at main+0x233a3ec is used).
   3D World only: +0x6c0/+0x6c8 (U). +0x324 (clamped >= -4; zeroed on the ground or into a wall) (R: 0); +0x6c8 = 0.
   Water current (+0x658 bit 31 and +0x528 & 0x3000) (U). Then `y = cy' + y; x = dx' + x`.
6. Not in state 16 (R; state 16 skips to step 9):
   1. (+0x658 & 0x401) == 0x401 with vtable +0x468, or +0x658 bit 10 with +0x684 != -1: +0x658 &= ~0x1cf, +0x524
      bits 19, 20 cleared, vy = +0xc40. +0x658 bit 10 never here: U.
   2. **+0x274 towards +0x278 by |+0x284|** (halved when 0x12a9180 says low gravity, U) (R).
   3. +0x530 bit 15 (moving along an angle +0x268: U); else **vx = +0x274** (R).
   4. (+0x528 & 0xc0000) == 0x80000 (climbing, the +0xce8 object): U (+0x528 bits 18, 19 never). Else +0x528 bit 19
      cleared, +0xcf0 = -1, and **the rising flag: if +0x528 bit 14 and not `|vmax| / 4 < vy`, it is cleared**
      (and bVar6 = true for the water code) (R).
   5. In water (vtable +0x3e8 = 0x128d820): U (+0x528 bit 13 never). Else +0x684 = -1.
   6. **Gravity: `vy = max(vy + grav, vmax)`** (R); the scaling of grav and vmax (0.75 under a parachute with
      +0x5c8's +0x188, or the table 0.1/0.15/0.2/0.4 by |vy|, or the +0x2f8 factor) only when 0x12a9180 is true or in
      water: U (0x12a9180 is true only in an underwater-theme area or at night in sky / airship).
   7. **Held on a note block**: +0x524 bit 12 clear, vtable +0x450 (= 1) and (+0x658 bit 3 or +0x524 bit 20): `if vy >
      0: vy = 0`, `vy = max(vmax, vy - 0.1875)` (R).
   8. vx, vy, vz (+0x244); a slope (feet record angle != 0 with vy < 0) turns (vx, vy) along it: U (the chamber's
      floor is flat). +0x530 bit 21 caps (U). **`y += vy; x += vx; z += vz`** (R).
7. Water surface clamp (+0x528 bit 11): U.
8. —
9. Post-move: +0xd00 / +0x254 with 0xd853f0 (the actor base's "was pushed" test, below) and vtable +0x2e8: can set
   +0x520 bit 12 (P / U: it only matters with +0x520 bit 10, seen only in state 4). **The collision query 0x12941e0**
   (R; below). The state's post-collision hook (state object vtable +0x38: R, nothing for 0, 2, 12, 16). +0x4e8 (null).
10. +0x520 bit 30 with the state in {0, 1, 5, 6, 8, 10, 12} (a fall-off-the-course kill, 0x12a4ef0 -> state 15): U
    (+0x520 bit 30 never).
11. **The squash tests** (needs +0x534 bit 19 clear: R): which test is chosen by the profile's +0x3f0 table (+0x8e0,
    +0x900: the Bob-omb takes 0xd827a0 sideways, then 0xd822a0 up and down), then 0x128f500 cause 0xd (`solid_squash`,
    solid.md). The +0x65c bit 2 test (U: +0x65c is 0). The "pushed into a wall from inside" test with 0x107ac80 (needs
    +0x524 bits 13, 14 or 15: U).
12. +0x2c8 test of the colobj (0xc3402001) -> 0x128e8f0 (a kill by a hazard tile): only when +0x32c != 0 path: U.
13. **0x1294a80(actor, +0x520 bit 0 == 0)** (bookkeeping, below), +0x608 and +0x60c down by one (0 here), +0xcfc
    bit 9 (U), +0x5f0 towards 0 by 1 (0 here; +0x4e1 bit 0 clear).
14. vtable +0x308 (0x128d480: true, +0x4f8 is set) then +0x320/+0x310/+0x318 (states 5, 9, 8: all false): nothing (R:
    no effect). 0x1295280(actor, 0), 0x1295400(actor, 0) (below). The hit component's second half (vtable +8 of
    +0x6b0, 0x1208390: the hit worker's).
15. P: the model link (+0x28 -> +0x50) animation values, +0xbd0..+0xbd8 scale, 0x12958c0, 0x8b9460 (+0xb6c), the
    water-splash effects gated by 0x1295640 / 0x1295750 (they write only effect handles and +0xbe4 = 16), +0xc28.
16. Landing: +0x694 = 2 when +0x658 bit 6 was set and is not now (bit 6 never here); the landing dust (P) and, with
    profile byte +0x4e2 bit 1, vtable +0x160 (0x128c650, the actor's box) passed to 0xe65100 (U for the Bob-omb:
    +0x4e0 = 0x1000000, so +0x4e2 = 0; an item with that bit: the item worker's); +0x698 down by one; +0x53 = (+0x530 bit 0 clear) for the +0x6e8 object.

### 0x12941e0, the collision query's enemy side [G] (read in full)

1. Returns at once if colobj+0x107c bit 0 is set (it is set by 0x1079e20 at the end of each query and cleared by
   0x1079d00 in the next pre-update, so it never stops a query here; seen clear only before the first query).
2. Picks the sensor mode for the collision object (+0x358 object +8) from the profile's +0xe80 and vtable +0x590
   (tables at main+0x23ce550 / 0x23ce580; 7 with +0x534 bit 9): the solid part's input, constant for the Bob-omb.
3. **+0x660 = +0x658, +0x658 = 0, +0xc40 = 0**; the collision object's slot 0 (prepare).
4. +0x524 bit 4 or state 14: 0xe1bfe0 instead of the query and +0x320 = +0x680 = 0 (U: bit 4 only in state 4).
5. **0x1079e20** (below).
6. **Carried speed start**: if +0x658 bit 1 (on an actor) was set and is not now: +0x320 = colobj+0x1074 if +0x660
   bit 7 was set and is not now (U: bit 7 never), else (unless +0x524 & 0x1400390) **+0x320 = +0x254 (the ride step
   of this update)**; else if bit 6 was lost (U). (`bob_collide`: `carry = plat_dx`.)
7. **Carried speed decay** exactly as `bob_carry_after` (the 0.1 is vtable +0x340 = 0x1077ee0 = 0.1); +0x67c = the
   value; the +0x684 != -1 branch is U.
8. Vtable +0x348 (0x1077ef0: the +0x6e8 object; null for the Bob-omb, so false): **the head bump passed down a stack
   (0xd81e60) is unreachable for a Bob-omb** (only the springs enter 0xd81e60, once: the item worker's).
9. y + vtable +0x350 (0.0) against the area's liquid level (+0x60 object): liquid flags +0x658 bits 31, 32, 34 (U:
   no liquid in this area). +0x670 = the liquid's y.

### 0x1079e20, the collision object's query and the contact flags [G] (read in full)

1. colobj slot +0x20 (prepare). If +0x608 >= 1 (U, always 0): a lifted query. Else **0xe19390(core)** (the solid
   part's query).
2. **colobj+0x107c |= 1.** +0x524 bit 7 -> +0x254 = 0 (U).
3. **Ground**: when (vy <= 0 or +0x528 bit 0 or (+0x528 bit 1 and the feet record names an actor)) and core+0x2c8
   bit 0 and not colobj+0x3cd bit 0: +0x658 |= 1; unless +0x524 & 0xe000: bit 1 = the chosen feet record names a
   live actor, **+0x668 = vy, vy = 0** (unless +0x530 bit 20 or +0x68c >= 1: U), **bit 3 = (colobj+0x1044, the
   ground's kind, == 0x1b)** (never on the chamber's floor: the model clears it), bit 6 = core bit 8, bit 7 = core
   bit 10, bit 11 = core bit 12 (U), **bit 8 = any of bits 1, 6, 7**; bit 35 from core+0x2c9 bit 1 (U).
4. **Ceiling**: core+0x2c8 & 0x402000 and not colobj+0x3c1 bit 0 (with +0x6e8 null): +0x658 |= 0x1000000, | 0x2000000
   with core+0x2ca bit 0 (one-way), bit 27 for kinds 7..9, bit 30 for kinds 0x17..0x18 (U), **+0x66c = vy, vy = 0 if
   > 0** (unless +0x530 bit 20).
5. **Walls** (core+0x2c8 & 0xc3000000): left side (bits 25, 31, not colobj+0x3b5 bit 0): 0x1000, and 0x4000 when vx <
   0; right side (bits 24, 30, not colobj+0x3a9 bit 0): 0x2000, and 0x4000 when vx > 0; **then 0x4000 also when the
   wall is on the side it faces** (bits 24 + dir and 30 + dir, dir = +0x26c through vtable +0x158 = 0x8d8ab0), whatever
   vx is. Kind 0x1b adds 0x8000, kinds 7..9 bits 20 / 21 (U). **New in the model** (`bob_collide`, `BOB_FACE_WALL`):
   seen in 151 of 1,630 wall-pushing updates of the dumps (vx 0 under the parachute, or a turn); squash dumps
   0004000001 1379 -> 1553 one-step, 0000100000 4 -> 5 of 5 Bob-ombs exact.
6. **+0x524 bit 19 -> +0x658 |= 7; (+0x524 & 0x101000) == 0x100000 -> |= 0xb** (R).
7. A rising enemy with no ceiling found and a head taller than 16 px (colobj+0x1064 > 16) asks 0x12a90b0 for an actor
   ceiling: U (the Bob-omb's head is 15.9).
8. Bits 4, 5, 16, 17, 26, 28, 38 from core flags (U: never set in the dumps). colobj+0x1084 = the x the query moved it
   by when a wall was met.

### 0x1079d00, the step the move reads [G] (read; called from 0x128a2d0)

See 0x128a2d0 above: colobj+0x1074/+0x1078 = colobj+0x320/+0x324 (zeroed with +0x524 & 0x280) when +0x107c bit 0, else
0. colobj+0x320/+0x324 are 0 in every Bob-omb update of the long dumps (`bobw_trace`), so the move's step is 0 here;
who writes colobj+0x320 is the solid part's (core+0x310).

### The rest of the enemy base, read one by one

- **0x10782c0 [G], the sensors** (the collision object's prepare, once per query): copies set +0x6a0 of the table at
  main+0x23cb8b0 (0x40 bytes a set) into colobj+0x1050..0x1070: feet x0, x1, y, head x0, x1, y, side y0, y1, half
  width. The Bob-omb's set 0 is feet -4..4 at 0, head 15.9, sides 3..8 at -+7.9 (the model's constants, now read from
  the table). Changes: a model link state (+0x5c8 +0x28 == 1: sets 0xb/0xc/0x58/0x5a; never), +0x58 & 0x6000 scaling
  (big / small: never), +0x524 bit 21 scale (never), **+0x528 bit 2: side y1 = head - 1 (14.9)** (the parachute sets
  it; the model now tests that bit, not the state), +0x52c bits 4, 7 (rotated sensors, 0x1079c30: never), the +0x6e8
  object (null). Then the core's sensor records (feet colobj+0x29c, head +0x290, right +0x278, left +0x284 with the
  width negated), each disabled by +0x524 bits 24, 25, 26 (never).
- **0x1294a80 [G]** (after the squash tests): size +0x28c/+0x290 = the +0x544 size table (main+0x23cd0f0; kind 0 here)
  times vtable +0x2b8 (1.0), +16 when big; the box from vtable +0x2c0 (0x128d260) against the area's zone rectangles
  (lRam2c55080 +0x138): inside -> +0x520 |= 0x18, else +0x520 bit 3 cleared (+0x520 bit 3 only matters in Carried's
  "holder gone" branch, which is U); the +0x568 object (0x1073660); then with the argument (+0x520 bit 0 clear) the
  actor base's area-out check 0x8d98c0 (the Bob-ombs never leave the chamber). Nothing the model keeps changes.
- 0x128d260 [G] (vtable +0x2c0): the box (half sizes from +0x2c8 = 0x1077e30, (h * 0.5 + 16) * 0.5 about x + +0x2f8,
  y + +0x2fc) into its argument: a pure getter.
- 0x128c650 [G] (vtable +0x160): the actor's box from +0x28c/+0x290 about the point given + +0x2f8/+0x2fc, ordered,
  then the +0x4e8 object's +0x38 (null): a pure getter (its 12,390 entries come from callers outside this list:
  the hit pass).
- 0x128e550 (vtable +0x510): the slope class (0..4) of the chosen feet record's angle into its argument: a pure
  getter (presentation: the walk animation); 0 on the flat floor.
- 0x1295280 (z): +0xcfc |= 0x800 and **+0x238 (z) = 0x12bf7b0(+0x4f8, ...)** by the state class (8 off the ground,
  1 / 0 on it, 4..7 for states 11, 13, 14, 16). The model keeps no z: the solid and hit tests here are in x, y only
  (solid.md, hit.md). **partial** for that reason only.
- 0x1295400, 0x1295ca0, 0x12958c0, 0x128e510: the model's matrix, animation and sound inputs (+0x5d8, +0x5dc..+0x5ec,
  the model's +0x60/+0xa4, its vtable +0x268/+0x270): presentation. 0x1295400 also starts the +0x5ec turn timer (10
  when the facing changes with +0x524 bit 3), read only by itself.
- 0x1295640, 0x1295750: water-splash conditions (they read only; their callers in 0x1290e30 write effect handles and
  +0xbe4): presentation.
- 0x128d720 (vtable +0x388): the model's animation query. 0x128df00 (vtable +0x470): false (needs +0x52c bit 19).
  0x129b6a0: looks up the actor linked at +0x548 (none). 0x12a55d0: isKindOf for two enemy classes. 0x1085db0: the
  enemy class's isKindOf. 0x1078160: (+0x58 >> 13) & 3 (the size class). All pure.
- 0x1078a20: false (+0x530 bit 0 clear). 0x1078aa0: returns 0.
- **0x10853b0, the Bob-omb's fuse component** (Bob-omb only): its state comp+0x10: 0 waits for a trigger at comp+0x100
  (none before the Bob-omb dies), 1/2 light it, 3 counts comp+0x8 down and at 0 kills the Bob-omb by 0x128e8f0 (the
  explosion, cause 5 / 7); the rest are its light and sound (P). Before 4,930 it stays in state 0: nothing.
  0x1085bc0 resets comp+0x228 bits and comp+0x22c = -1 each update (P). 0x1085ad0: registers or unregisters a shape of
  the component in the area's lists (0xe2a020 / 0xe29f40) from an owner given by the caller (comp+0x10 != 0 or no
  owner: unregistered). The Bob-omb offers nothing to stand on in the dumps; the item and solid parts' business if an
  item ever stood on a Bob-omb.
- 0x1083bc0 (state 0's vtable, each update): s0+0x74 = 0; a branch for the update after state 1 (prev state 1: never).

### What the reading changed in the model

- **The facing wall** (0x1079e20): +0x658 bit 14 also when the wall is on the side the actor faces (`BOB_FACE_WALL`).
  both.sh: squash dump 0004000001 one-step 1379 -> 1553 / 1742, free-running 843 -> 1079; 0000100000 4 -> 5 of 5
  Bob-ombs exact, one-step 3582 -> 3583 / 3583; nothing else changed. Bench (with the other workers' edits of the same
  hour): 75.9 / 44.0 / 35.9% -> 76.0 / 44.6 / 36.3%.
- The sensors' side top under the parachute is now taken from +0x528 bit 2 as 0x10782c0 does (head - 1), not from the
  state number (no count changed: the bit is set exactly while in state 2).
- Comments of `bob_step_pre` and the Bob struct now name where each timer counts down; `bob_step_post` names where
  +0x528 bit 27 is cleared.

### Fits and "seen, not read" items: where each stands

| Item | Now |
|---|---|
| +0x2e0 / +0x2e4 / +0x2bc count down | read: actor base prologue 0x8d7c70 (+0x2bc's "at 8: 7 and vtable +0x140" never applies here) |
| +0xc38, +0xc3c, +0x53c count down | read: 0x128acc0 |
| +0x528 bit 27 lasts one update | read: set by 0x11ff860 (hit worker's), cleared by 0x128b250(actor, 2) after the update |
| the move's own step colobj+0x1074/+0x1078 is 0 | read: copied by 0x1079d00 from colobj+0x320/+0x324, which are 0 in every dump; who writes colobj+0x320 (core+0x310) is the solid part's |
| state targets after 12, 2, 16 | read: all go through 0x1298b90 (or its inlined copies), which gives state 0 here (+0x520 bits 28 / 25 and the +0x470 / +0x4c8 state objects decide; the latter are null for the Bob-omb) |
| state 0's enter with the end-of-throw argument | read: the plain case (the argument's isKindOf 0x1052f60 matches none of the ids tested) |
| Turn back to Walk "when the animation flag is set" | **open**: the model's flag (vtable +0x208 of the model at state object +0x10, i.e. the animation has ended) is taken as true; where: the model (0x11d.. animation code) |
| the head bump passed down a stack (+0x258 stop test, 0xd81e60) | read: unreachable for a Bob-omb (0x12941e0 needs the +0x6e8 object, null here); only the springs enter 0xd81e60 |
| the same-place touch timer (+0x2a8 of the hit component at actor+0x6b0) | counted down in main+0x1209ba0 (the hit component; hit worker's); the Bob-omb's Carried / WaitInAir exits zero the component's +0x2a4 |
| the first update of a new note-block bounce actor and its rider lists (held, not registered, at a = 0 after an earlier maker) | **open**; read so far: the rider pass 0x13955d0 is exactly `bob_block_process` (phases, the countdown 3 for a version level >= 3, the let-go at state 5, prev launched when phase != 3, cur launched when the phase count is not 0, then prev = cur), the touch 0x1396470 is exactly `bob_block_touch_at`'s register-then-hold-unless-in-prev, and 0x138b5d0 is the set-off's pass-then-clear. Still to read: the bounce actor's states (state table at actor+0x4a0; updates 0x138b570 with its timer +0x4b8, 0x138a6a0 which runs the pass on a state's first update only after state 5 or with +0x54 bit 0, and 0x138f6d0) and its creation (0xd642e0 from the block's 0x1387470 / 0x138d28c) |
| the list rotation at bounce age 14 | **open**, same functions: at a = 14 the actor changes state (0x138b570's timer or 0x138a6a0's 0x138f6d0 test) and the model's `prev |= cur` there is still a fit |
| a spring's hold before the Bob-omb's update; pressed-spring hold + launch in one update | the spring's (item worker's); the enemy side (0x128c920 / 0x128c950 / 0x128c9d0) is read |
| CapBound (thrown up by a spring) | **open gap** (BOB_GAP_SUB): entered through 0x1081e10 (state 12's entry with an argument); its enter 0x10814d0 and update 0x1081730 are not entered in the reference trials but occur in the chamber |

## For the other parts

- **solid**: the move's step (colobj+0x1074) is copied in the pre-update by 0x1079d00 from colobj+0x320/+0x324 (=
  core+0x310/+0x314) when colobj+0x107c bit 0 (set at the end of every query by 0x1079e20); 0 in every Bob-omb dump.
  The sensors' masks (0x1078ab0) include colobj+0x3cc bit 30 from +0x368 object byte 2 and +0xcfc bit 1 (both vary
  for the Bob-omb): what that mask decides is yours. 0xd848e0 (the contact callback with the stood-on actor) raises
  the sensor object's +0xc and +0x3d8 down a stack; not modelled. The facing-side wall flag (+0x658 bit 14) is now
  made in `bob_collide` from SOLID_WALL_L/R and the facing; an item built on the same base (0x1079e20 is shared) gets
  the same rule.
- **items** (the same base, [G] above): the note-block launch reads the profile's +0xd80 (or +0xda0); the spring
  launch +0xd10 (or +0xd30); 0x1079e20's wall/ground/ceiling flags, 0x12941e0's carried-speed rules and 0x128a2d0's
  ride clamps hold for items too. The functions of these ranges entered only by profiles 28/48/49/70 (0x107b670,
  0x107cbc0, 0x107b990, 0x1295f40 (the item squash test), 0x107e950, 0x10590d0, 0x10590f0, 0x1059280, 0x12986f0,
  0x128c350, 0x1052660, 0x10553d0, 0x1055840, 0x10558a0, 0x10558d0, 0x105d3c0, 0x128d4e0, 0x128e4e0, 0x1298940,
  0x107b870, 0xd5fc80, 0xd62670, 0xd83ac0, 0xd84ed0, 0xd83c70, 0xd84dd0, 0xd84cb0, 0xd60870, 0xd61050, 0xd84ff0,
  0xd850f0, 0xd83eb0, 0xd81e60) are left unread for the item / claw worker.
- **hit**: the same-place touch timer +0x2a8 of the hit component is counted down in 0x1209ba0; Carried's and
  WaitInAir's exits zero the component's +0x2a4; 0x128cae0 is already in hit.h.
- **blocks** (no owner yet): the bounce actor's state functions listed in the table above.

## The note-block bounce actor (profile 36), read (blocks subsystem, now this part's)

Tests: use a private copy of `simwork/item/both.sh` (this part's is `simwork/enemy/both.sh`, writing to
`simwork/enemy/`): **the shared both.sh is not safe for two workers at once**, it builds into and writes its output
to fixed paths in `simwork/bob/` and `simwork/item/`, so concurrent runs overwrite each other's binaries and results.

**States** (machine at actor+0x470: current +0x478, count +0x47c, previous +0x480; nodes registered by main+0x1386488
with their names): 0 cBlockState_Wait (enter 0x138a420 empty, update 0x138a360, exit 0x138a2b0), 1 BoundUp (0x138a430 /
0x138a520 / 0x138a5a0), **2 BoundDown** (enter 0x138a5f0, update 0x138a6a0, exit 0x138a770), 3 Break, 4 Rolling,
**5 OnpuBoundDelay** (enter 0x138b550, update 0x138b570, exit 0x138b5d0), 6 ChikuwaRestore. A note block uses 0, 2, 5.

- **Wait update 0x138a360**: +0x558 down by one; only for actors with +0x54 bit 0 (a bounce actor). Fresh (previous -1):
  the direction from +0x54 bits 4-5 (3 = hit from above) -> state 2 BoundDown (else 1); +0x4d8's +0x2e4 = 3. Back from
  state 5 (previous != -1): deleted (+0x52 = 1) unless 0x138ff80 or its timer +0x4b8 holds it (0 here): the actor is
  gone in the update after a = 17.
- **Wait exit 0x138a2b0** (a touch sets it off from Wait, i.e. a landing at a = 17): with a previous state, 0x1388e20
  restores the tile in the grid (kind by the block type) and the note block's actor is deleted (+0x52 = 1; types 1, 2, 5
  keep it with +0x4b8 = 0x21). So a landing at a = 17 does not reuse the actor: the model's "the actor ends; a landing on
  this update makes a new one" stands (checked; the new actor's making is the block's 0x1387470 / 0x138d28c -> 0xd642e0).
- **BoundDown enter 0x138a5f0**: the motion's start (0x138f990(.., 3): speed +0x4c0 = -4.3, target +0x4c4 = 4.3, step
  +0x4c8 = 0.64, offset +0x4cc = 0), the solid shape's +0x268 |= 0x2000, an effect (P).
- **BoundDown update 0x138a6a0**: on its first update (count 0) with previous state 5 (set off again) only the rider
  pass; with previous 0 (fresh) and +0x54 bit 0, as on later updates: **the motion 0x138f6d0** (speed towards the
  target by the step, offset += speed; y = 1328 + offset; `bob_bounce_y`, which replaces the table of seen y values), then
  **the rider pass 0x13955d0**, then if the motion ended (offset back above 0) state 5 (types 4 and 0x56, the note blocks).
- **OnpuBoundDelay enter 0x138b550**: timer +0x4b8 = 3. **Update 0x138b570**: timer down, the rider pass, at 0: Wait.
  **Exit 0x138b5d0**: if the new state is 2 (set off again), one more pass; then the rider component is cleared.
- **The touch 0x138d6b0** (the block's contact handler 0x138ceb0 case 0x10): unless +0x4bc != -1, state 3, or a fresh
  actor still in Wait: records the direction, changes at once to BoundDown (from above) or BoundUp. **The rider touch
  0x1396470**: not if in the done list; appended to the current list; held (+0x1f0) unless in the previous list.
- **The rider pass 0x13955d0** = `bob_block_process` (phases; the countdown 3 when the version level >= 3; at state 5 the
  previous-not-current riders are let go and the phase becomes 3; previous-not-current-not-done launched unless phase 3;
  current-not-done launched when the phase count is not 0; previous = current). The player branch is not used here.

**So the passes run at a = 2..17 for a fresh actor (none at a = 1, where Wait's update only changes the state) and at
a = 1..17 after a set-off (the exit pass, then BoundDown's first update).** This replaces both fits:
- the list rotation at a = 14 (`prev |= cur` without a launch) is a normal pass (BoundDown's last update; the actor is
  not yet in state 5 at the pass), after which the state changes;
- a second rider on a block made earlier in the same frame is registered and held as any other (0x1396470); it is the
  missing a = 1 pass of a fresh actor that keeps its registration in the current list until the a = 2 pass, so it is
  launched at a = 3 (cls40 0202000008 Bob-omb 222 at 2,933 and the others listed above: unchanged). `BOB_A0_NOREG` is gone.
  Both checkers are unchanged with the read rules (every count identical, both builds).
- **An item setting a block off in its own update**: the same touch (0x138d6b0 through `bob_block_touch_at`, which item.h
  calls from its query): the set-off pass, then BoundDown at once with the component cleared; the Bob-ombs, updating
  after the items, meet an actor at a = 0 that was set off (maker 0), which registers and holds them, and its a = 1 pass
  runs. The checkers still take such set-offs from the dump (bob_check, item_check); a simulator gets them from item.h.

## Triage of the unclassified functions (other, engine, sead math, area, managers; 719 unread at the start)

Done with `simwork/enemy/triage.py` over the pseudo-C (626 decompiled for this, into `extracted/decomp303/`; 72 are
outside main: the sdk module, or main's import stubs at main+0x1cb7xxx) and by reading the hubs. Statuses set in
batches, each with its reason in the inventory:
- **empty** (26): irrelevant. **thunks** (7): dispatch. **pure** (152 with no store and no call; then 200 more whose own
  code stores nothing through a pointer): ported as "its effect is its result, used by the ported caller; its callees
  are inventoried on their own".
- the sead state machine core 0x8b9490 / 0x8b9460 / 0x8b9320 / 0x8b8fa0 and its construction; 0x12a9180 (the low-gravity
  test, read); sdk strcmp 0x44b8d80, the sdk mutex and its import stubs: ported (no game state).
- sound (0x666af0, 0x666da0, 0x666d40, 0x666b70, 0x667790 and their internals 0x5ab8c0, 0x5aba20) and the model
  animation players and controllers (0x639650, 0x3f1020, 0x3f21d0, 0x3f22b0, 0x3efc10, 0x63a540, 0x142f6d0, 0x142cff0,
  0x1430330, 0x142c920): irrelevant. **Not quite presentation**: the animation state is read by one game rule, Turn's
  return to Walk (the model's animation-end flag, taken as true; open, above).
- **What the triage turned up that writes kept fields:** 0x8d6e30 (actor construction: the base fields of each bounce
  actor made; covered by BobBlocks), 0xe188f0 (a collision core's records reset at construction: the solid part's),
  0x12bf7b0 (the actor's z +0x238 by layer: not kept, partial). The other stores into +0x230..+0x2a0 that the scanner
  flagged (0x2baad0, 0x2bad30, 0x2bd280, 0x2bd520, 0x58dab0, 0x58ea40, 0x2be700, 0x647690, 0x6477f0, 0x2db9c0; 1 to 6
  entries a trial) are on objects that are not the actor (their callers pass heap / model objects); left unread with
  that note.
- **Left unread:** 245 in "other" (228 entered in Bob-omb updates, 3.4% of the entries), 26 engine, 16 sead math, 2 area,
  1 manager: mostly the model layer (main+0x58xxxx..0x5bxxxx), heap and list primitives (main+0x27xxxx), effects
  (0xdbexxx), and sdk functions without names.

## 2026-11-15: Turn's flag, CapBound

- **Turn's return to Walk** (0x1050d80 -> 0x1047e10): the flag is the model's vtable +0x208. The Bob-omb's model (actor+0x5c8,
  vtable main+0x28f9f30, read in `runs/heap1_trace/heap_2400.bin`) has +0x208 = main+0x11d8b10, which **returns 1**: no
  animation is consulted, only +0x53c (8 at Turn's enter) decides. The model's "taken as true" is the game's rule (all 28
  turns in the long dumps last 8 updates). A Bob-omb turning an update early or late must come from what starts the turn
  (+0x658 bit 14 from the facing wall, now ported, or +0x528 bit 27 from the hit callbacks), not from the turn's length.
- **CapBound** (read, **not ported**; still `BOB_GAP_SUB`): state 12 is entered with an argument through 0x1081e10 (thunk of
  0x104dc80, which picks the sub-state from the argument's kind: 1 CapBound for kind 0 / no argument, 4, 6, 9, 7, 5 for
  others) after the base's 0x1051700 has set the throw: facing from the argument (+0x14), `+0x274 = (1.0, or 1.5 when
  the thrower's vy > 0, plus |thrower's vx| / 2 when it moves the facing way) * dir`, `vy = 2 (3 when the thrower rises) +
  min(thrower's dy, 6) / 2` (the thrower's step from +0x230 - +0x304 when its +0x338 object holds it, else its vx),
  +0x524 bits 19, 20 cleared, +0x288 = 0xff. **CapBound's enter 0x10814d0 lights the fuse**: +0x278 = dir, drops the
  parachute (0x128f0a0), the model's animation 0x42, 0x128ea90, 0x1290a30, +0x52c |= 0x80001, +0x528 |= 0x200000, and the
  fuse component (actor+0x4e8, class 0x2853068) goes to its state 1 with its timer from its vtable +0x88 (unless +0x520
  bit 10), +0xcfc |= 0x1000, +0x6a8 bits from a global mask. **So a Bob-omb thrown up by a spring explodes later on its
  own** (0x10853b0's state 3 kills it with 0x128e8f0 when the timer runs out): a death the model does not make. To port
  next: CapBound's update 0x1081730 (172 lines) and exit 0x1081790, the fuse's vtable +0x88 (its timer) and states 1..3
  of 0x10853b0, and which spring event passes which argument kind (the spring's code, item worker).

## 2026-11-15, where this round stands

Done this round: Turn's flag (read: constant 1, above), CapBound (read, not ported, above), and the Bob-omb's side of
being crushed:

- **Which Bob-ombs can be crushed** (main+0x10bf7f0, read; the crush-at-the-switch test's filter): not with +0x520 bit 10
  (set only by the death, 0x1296da0: `+0x520 = (+0x520 & ~1) | 0x400`); always with +0x520 bit 7; not with +0x524 &
  0x400010 (bit 4 is set only by state 4's enter 0x1081e20 and cleared by the state enters 0x12968b0 / 0x1296da0; bit 22
  never); not in states 7, 11, 13, 14 (never here) or with +0x524 bit 25 (never); else by the profile's kind +0x920 (5 for
  a Bob-omb: crushable). So **a living Bob-omb is crushable in every state it takes here (0, 2, 12, 16), pinned or not**;
  only an already dead one (state 4) is not. The squash before the switch (main+0x1290e30 -> 0x128f500 -> 0x128e8f0) has
  no such filter on the Bob-omb's side: the death function only refuses a Bob-omb already dead (+0x520 bit 10). Nothing
  of the Bob-omb's own state makes it immune while pinned; the two overnight candidates' crushes are the squash test's
  (collision part) and what follows it (hit part).

Not reached this round (in the coordinator's order): the partials 0x1085ad0, 0x1078ab0 (colobj+0x3cc bit 30), 0xd848e0,
0x128b250 in full and its place relative to the hit pass, 0x12bf7b0 / whether z is read; the blocks' contact handler
beyond feet-from-above and the Break-state functions; the remaining 245 of "other". CapBound's port needs 0x1081730,
0x1081790, the fuse's vtable +0x88 and 0x10853b0's lit states.

## CapBound and the fuse, settled (2026-11-15)

- **CapBound is not entered in this chamber.** Long dumps of four trials (`bobw_trace`: 0000000000, 1001000041,
  0110820000, 0000441002): all 17,741 Bob-omb updates in state 12 are in sub-state 2 (SideBound, the carrier's throw);
  sub-state 1 never occurs. A spring launches a Bob-omb through the enemy's vtable +0x1c8 (main+0x128c950: vy = 5.5,
  `bob_ev_spring_launch`), which changes no state; state 12 with sub-state 1 needs a change argument of kind 0 through
  0x1051700 / 0x1081e10, which no actor in this chamber passes. (The earlier note "CapBound seen after a claw's spring"
  is not borne out by these dumps.)
- **The fuse** (component at actor+0xd20, pointer +0x4e8, vtable main+0x28bb488; read from the heap dump): its state
  (comp+0x10) is 0 in every Bob-omb update of those dumps. Its timer (vtable +0x88 = main+0x1085c10) is **240 updates**:
  a Bob-omb lit after its spawn at 2,258 would explode by about 2,500, well before 4,930. So if any input ever brought a
  Bob-omb into CapBound, that would be a death and an explosion the model must make. None does in 117,000 game trials
  (no self-explosion, death kind 5 with cause -1), and the code path needs a kind-0 change argument that nothing here
  produces. The model keeps `BOB_GAP_SUB` for state 12 sub-states other than SideBound as a guard: a trial that ever
  reaches one is refused rather than guessed.
- So CapBound's update and exit (0x1081730, 0x1081790) are not ported: unreachable here.

## acc10 (2026-11-16): a set-off's pass lets the block's other riders go at once

`bob_block_touch_at` ran the set-off's exit pass (main+0x138b5d0: one pass of OnpuBoundDelay, then the component
cleared) but kept only the toucher's own launch. The pass also lets go (+0x200, +0x524 bit 20) the riders registered at
the last update and not this one, and launches whatever it launches, at once, in the toucher's query. Now
`BobBlocks.xrel / xlaunch` carry those bits and chamber.h applies them right after the toucher's update
(`ch_block_events`, release first). 08c1248128 (10 blocks): Bob-omb 224 landed on tiles 3 and 4 at 4,582, held by tile
4's block (in its last state); at 4,583 its feet are on tile 3 only, and Bob-omb 222's landing sets tile 4 off: the pass
lets 224 go (the game's +0x524 bit 20 clear at 4,583, +0x658 still 0xb); the model kept it held and launched it at
4,585. Exact to 4,952 now. (The checkers bob_check / item_check / coin_check drive their own BobBlocks and do not apply
the bits: unchanged.)

**A Bob-omb on a coin block an explosion breaks after the flip is bumped** (chamber.md "acc10"): vy 3, knocked 1.5
away from the block's middle, into the Down state with its fuse (0420381901 Bob-omb 221 at 4,934/4,935). Not ported
(attack 10 through main+0x128c510 -> main+0x128f500, the Down state, the fuse): chamber.h runs it on without the
bump (`CH_BRK_GIVEUP` 0; 1 refuses the trial, `CH_GU_BUMP`). To port: main+0x128c510 (EnemyBumpHit), the Bob-omb's
reaction to attack 10, its Down state and fuse.
