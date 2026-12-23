# Loose items in the chamber: springs (profile 48) and P-switches (profile 49)

## acc17 (2026-11-26)

- `ITEM_LAUNCH_KEEP` (`Item.cfc21`): +0xcfc bit 21, set by a spring's launch (main+0x128c950), cleared at the update's end
  (main+0x128b250), is the second way into main+0x1079e20's head exception (`item_head_rider_keep`): chamber.md "acc17"
  item 11.
- `ITEM_HELD_CARRY`: as bob.md "acc17": in state 16 the move still adds the ground's step and +0x320 (items and coins).
- +0x658 bit 3 from the chosen feet record's kind and the touch of every note block box the final feet cast hit
  (`SOLID_GNOTE`, `SOLID_NBOX_TOUCH`, `bob_note_box_touch_m`): chamber.md "acc17" item 9.

Working notes of the item part of the chamber simulator (`item.h`, `item_check.c`). **Status 2026-11-14, late.**
"Seen" = in the dumps, "read" = in the game's code (main+ offsets, v3.0.3), "checked" = the checker agrees bit for bit
on the dumps. [G] = the game's rule for any spring / P-switch / enemy, [C] = this chamber only.

## mach4 (2026-11-15, night)

`item_head_rider_keep` (main+0x1079e20's head branch: no head flags and no vy = 0 for an item launched faster than 6
into something standing on it; `Item.r258`, `Item.onme[]`), `Item.ftop_lo/hi` (the carrier list's touches): chamber.md
"mach4 round". The loose coin as a claw candidate: next (chamber.md, claw.md).

## Hand-over (2026-11-15, mach2 round)

New: `Item.qy`, `Item.feet_link` (item.h `item_feet_link`: a rider rides only while its last query linked it;
chamber_init.h regenerated for the size, the first 280 bytes unchanged); item_step_at rides through solid.h's
`solid_ride` path only when linked; item_check / coin_check fill the link from the collision core (+0x2a0, +0x2a8,
+0x2b4); `item_coin_enter0` draws the coin's direction again after a carrier's throw (main+0x13698e0). Checkers
unchanged on every test. Open for items: the half ride onto a rising spring top (sections below; solid's), +0x684 for
the coin.

## Hand-over (2026-11-15, coin round)

The loose coin (profile 75) is ported and checked: section "The loose coin" at the end (rules, the gameplay random
generator, `coin_check.c`, what is not read). Benchmarks in chamber.md "Where it stands (coin round)": 87.4% / 69.0% /
64.9% (from 86.7 / 65.6 / 64.7); trials with a coin 84.4% / 60.5% / 50.4% (from 72.9 / 46.6 / 48.9), the others
unchanged. Next for the coin: dump more coin trials at `--dump 75 --len 0x3400` (simwork/hit2/coinlist.txt has 700)
and run coin_check on them; read the code from the tile hit to the coin actor (the 4th draw = the direction, the box's
tile order); then the classification's commonest kind, the one-ulp ride on a moving P-switch (solid's, item.md "The
ride on a sliding P-switch").

## Where it stands

`item_check`: one-step = updates exact / updates checked (every update 2201..4930 of every spring and P-switch,
held ones included; "apart" = the update a claw takes or lets go of an item, re-synced from the dump); free-running
= updates before each item's first difference, summed over the trial's items (the item's own state carried, everything
else from the dump; dropped items start from `item_drop_init` at 2200).

| Trial | before (old item.h, own tiles, held included) | one-step now | free-running now |
|---|---|---|---|
| 0000000000 | 3014 / 5316 | 5316 / 5316 | **5316 / 5316: every item exact to 4930** |
| 0000000001 | 2553 / 8049 | 8042 / 8046 | 3250 / 8046 (238 exact) |
| 0000080000 | 4516 / 8049 | 8046 / 8046 | **8046 / 8046: every item exact to 4930** |
| 1001000041 | 9045 / 16248 | 16233 / 16236 | 13243 / 16236 (120, 148, 172, 238 exact) |
| 0000441002 | 6859 / 16248 | 16234 / 16236 | 15576 / 16236 (all exact but 238, 110) |
| 0110820000 | 6995 / 16248 | 16225 / 16236 | 12842 / 16236 (142, 164, 174, 238 exact) |

**2026-11-16 (solid.h's ride, cells, ties, box feet test, both-hit rule):** one-step / free-running now 5316 / 5316,
8043 / 3254, 8046 / 8046, 16234 / 13247, 16235 / 15710, 16235 / 15736 (same trial order). `ITEMDBG=<serial>` makes
item_check print the model's place, ground and hit point each free-running update.

**Every item's first free-running difference that remains** (9 items; the hit-phase events on the item are still
applied from the dump):

| Trial, item, update | What | Cause (as far as found) |
|---|---|---|
| 0000000001 108 2366; 1001000041 108 2366 | x one ulp | the ride step's segment end: see "The ride step" below |
| 0000000001 229 2700; 0000441002 238 4405 | **settled 2026-11-16** (bob.md "the relaunch at a = 14"); was: released instead of held on a note block | a rider registered at a = 13 (bob.h's new "reached the bounce top" rule) is set off again at a = 14 by its own touch: the game launches it (which, with +0x658 bit 3 clear at that moment, only clears +0x524 bit 20); bob.h returns 0 for a rider registered the update before. Want for bob.h |
| 1001000041 229 4503 | **settled 2026-11-16**: items ignore carriers' side shapes (solid.md, main+0xe20970 shape +0x268 bit 22 vs the sensors' mask 0x200000). Was: pushed by a carrier's left face moving into it | the game does not push this stationary sensor that the face comes onto; "no hit when the sensor did not move and the face did" fixes it and loses a squash (0400000000), "the carrier's sides as the last frame left them, for items" fixes it with no loss on the items but loses Bob-ombs: the game's rule is not found |
| 0000441002 110 4797 | stays on carrier 258's top in the model, falls off its left end in the game (x 155.997 after the move, the extended top starts at 156) | **settled 2026-11-16**: the carrier is not in the feet's search cells (solid.md "The grid cells") |
| 0110820000 156 2898 | y (lands 3.3 px lower in the game) | **settled 2026-11-16**: the feet on a box take main+0xe32260 (solid.md "Boxes: the feet test") |
| 0110820000 229 3570 | x (the game stops at 72.28) | **settled 2026-11-16**: it rode P-switch 164's *box*, which was unregistered that frame (no ride); the model rode the top by the shared id. Now `Item.on_box` / `Bob.on_box` say which shape (record attribute 0x100000 = box), ground_last = 1000 + box index for a box, and a top/box tie at equal height goes to the shape ridden last, else to the box (solid.md "Ties") |
| 0110820000 156 4375 | the model's head stops under P-switch 164's box (still at its last place), the game's does not | **settled 2026-11-16**: 164 stands on 156, and main+0xe207b0 ignores the shapes of an actor standing on the sensor's owner (solid.md "Shapes of an actor that stands on me") |
| 0110820000 229 4042 | x 107.63 / 105.5 (and lands) | **settled 2026-11-16**: P-switch 164's top goes off (+0x2e0 6 -> 2) when its box comes on (3,645); item_check now passes a P-switch's top only while its +0x2e0 = 6 (the simulator: the top is on exactly while box_mode = 1). bob_check cannot read it (ref_trace has 0x1000 bytes) and still passes every top |
| 0000000001 / 1001000041 108 2370 | the game takes the "pressed on a spring" path (no own move) and clears +0x524 bit 19 after its move | **settled 2026-11-16 (checker)**: the event is the hit pass's **side throw to the left** (enemy 0x128c9f0 -> 0x1051700 -> 0x1052180: +0x404 = 0, s12 sub 2, +0x2e4 = 2, spd -3, tgt -1.5, vy < 2.4 so +0x524 bits 19/20 cleared and vy = 2.4, +0x658 = 0x40000), apparently by carrier 258 (x 88, y 1450, on the vertical side of its track; the only actor near besides spring 229). item_check no longer applies a let-go before the step when the dump shows that throw. For hit.h: carrier 258 throws item 108 (held pressed on flying spring 229) at 2,370 |
| 0110820000 156 4431 | vy 4.375 -> 0 with nothing else changed | **settled 2026-11-16**: not a hit-pass event; the head bump passed down the stack (229 -> 164's box -> 156's top), main+0xd81e60 (see "A head bump passed down a stack") |

Changes of this round (2026-11-15): the ride is a separate addition before the move in every state, also while held,
with solid.h's `solid_top_dx_at(top, x at the last update)`; the move runs in state 16 only on the "pressed on a
spring" path; +0x658 bit 14 is also set for a wall on the side the item faces (main+0x1079e20, whatever its vx);
the one-way ceiling flag comes from solid.h's `SOLID_CEIL_OW`; **a spring's feet get no margin on a spring's top**
(its sensors' attribute flags core+0x3b8 = 0x86000000, bit 31, where a P-switch and a Bob-omb have 0x6000000;
main+0xe2b3c0 step 3: bit 31 with kind '$' = no margin; this also fixed the three "held spring on a carrier's top"
patterns, which were landings on the other spring's top); the note-block touch passes the feet's place before the
query (bob.h `bob_block_touch_at`, and the checker's shadow blocks estimate it from the dump); **a carrier side's
margin only when that side sensor touched the same shape at the last update** (not after touching nothing, which
solid.h also allows: `item_collide` passes -3 for "nothing" to solid_query; seen: 0000441002 238 at 3,283 and
0110820000 142 at 3,341, a sensor already 0.42 / 0.17 px inside a carrier's face is not pushed out; no case got
worse); the checker applies a spring's hold-and-throw in one
update (bit 19 never visible) and a bounce off an enemy also for a P-switch held by a spring.

Nothing is counted apart any more: the claw's take and let-go are modelled (`item_ev_claw_take`, `item_ev_claw_release`,
`item_held_exec` = bob.h's checked `bob_held_exec` for the same state functions). In one-step mode the start of a
WaitInAir is taken from the dump's sub-state (the component's flag comp+0x40 is not in the record). Items exact
free-running to 4930: 238 in 0000000000 and 0000080000, 120 in 1001000041, 132, 176, 229 in 0000441002, 174, 238 in
0110820000. (Before: the old checker stopped free-running at the first difference, the first update of every item.) Items exact
free-running to 4930: 120 in 1001000041, 176 in 0000441002, 174 in 0110820000. What stops the others: claws letting go
(re-synced, not modelled), a claw's take on a track corner, the hit-phase events whose decision is not modelled (thrown
by a carrier, bounce off a Bob-omb, spring-spring push: all applied from the dump in the one-step check), the ride on a
sliding P-switch (few ulps, below) and a held spring on a carrier's top.

Build and run (repo root):

    cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/item/item_check levels/3V8-C74-BMF/sim/item_check.c -lm
    extracted/levels/3V8-C74-BMF/simwork/item/item_check [-v N] [-a] [-sig] [-s serial] <name> ...

It reads `runs/itemwB_trace/<name>.mem` (items only, profiles 48 and 49, records of 0x5800 bytes: the whole item with
its collision object and core; `oracle.py itemwB --dump 48,49 --len 0x5800`) and `runs/itemw_trace/<name>.mem`
(profiles 136, 28, 48, 49, 70, 36 at 0x1800 bytes) for the other actors. `runs/itemwN_trace/` has the note-block
bounce actors at 0x2400 bytes; `runs/itemwL_trace/0000000001.mem` one trial at 0x9800 to 2760. It includes `item.h`
(which includes `solid.h` and `bob.h`) and `claw.h` (the claws' pass-1 put of a held item).
Scratch: `extracted/levels/3V8-C74-BMF/simwork/item/` (`traj.py <run>/<name> <serial> <from> <to> [f|x|b|q<hex>]`,
`near.py <name> <serial> <update>`: actors near an item, `subs.py`: states and sub-states, `states.py`: an item's
state objects, `colliders.py`, `boxreg.py`: the P-switch box rule, `coll.py`, `core.py`). Ghidra project
`extracted/ghidra_quick303_item`.

## What item.h has, in update order [G unless marked]

One update of an item (`item_step_at`; the chamber simulator calls it in the frame's order, below):

1. spring only: its sideways push (`item_spring_push`, see the spring section), the rider search and the press
   machine (`item_spring_press`); P-switch and spring: +0xd29 counts down.
2. base timers: +0x53c, +0xc3c, +0xc38, +0x2e4, +0x2bc, +0x688 down by one (the Bob-omb's list; +0x688 added).
3. the state's update: state 0 (`item_s0_exec`), 12 (`item_bound_exec`), 16 (nothing: the claw moves it).
4. the move (`item_integrate` = bob.h's `bob_integrate`, the same code main+0x1290e30), not in state 16.
5. the collision query (`item_collide`: solid.h's `solid_query` with the item's sensors, then main+0x1079e20's flags,
   the note blocks through bob.h's `BobBlocks`, the carried speed +0x320).
6. spring only, after the base update: the throw (`item_spring_throw`).
7. after all actors: the hit phase. Events with their effect modelled and their decision not: thrown by a carrier's
   side (checker's `ev_side_throw`, = bob.h's `bob_ev_side_throw`), bounce off an enemy (`item_ev_enemy_bounce`),
   the spring-spring push (+0x17a4), a spring's hold / throw of an item rider.

**Sensors** [G] (collision object +0x1050, table main+0x23cef60, 9 floats per kind: feet x -4..4 at y, head at y + h,
sides x -+ 8 from y + lo to y + hi): spring kind 1: h 12.5, sides 5..9; P-switch kind 2: h 10, sides 5..8 (the old
table here said 3..6: that is kind 0). `item_sensors()`. Checked.

**State 0** (the item's state object vtable main+0x2934490, always sub-state 1 here: enter 0x1372cb0, update
0x1372e70, exit 0x13731a0) [G], checked: the spring adds its push +0x17b0 to x, y (vtable +0x6b8; the P-switch's
returns (0, 0)); on the ground (+0x658 bit 0 of the last update) speed and step are set to 0 (**an item never slides
on its own**); pushing a wall (+0x658 bit 14): direction flips and +0x320 = -(+0x320 * 0) (vtable +0x648 returns 0);
+0x524 bit 9 cleared. The P-switch's box mode (below). Entering state 0 (sub-state 1 enter, +0x684 = -1 and +0xd62 = 0
here): gravity -0.1875, target speed 0, fall limit -4, speed 0, **vy 0**. (+0x684 is -1 and +0x320 is 0 in every
dumped item update.)

**State 12, SideBound** [G], checked: the item's sub-state update main+0x136fdb0 is an exact copy of the Bob-omb's
0x1052380 (bob.md has the rule; `item_bound_exec`), plus the box-off call; its exit 0x1052660 is 0x1081980 without the
+0x52c / +0x528 clears. The bounce on landing needs the carried step's y >= 0 (collision object +0x1078); the cap is
FLT_MAX (main+0x2318eec). Entered from the carrier's side (hit phase; seen +0x658 = 0x40000 / 0x80000, vy 2.4, speed
+-3 or, when thrown again within 5 updates (+0xc3c != 0 after the item's own decrement), +-0.1 with target 3: the
checker had to apply a throw also to an item already in state 12).

**State 16, Carried** (state object vtable main+0x29332a8; Carried enter 0x1055610, update 0x10556a0, exit 0x1055770;
WaitInAir 0x10557b0 / 0x10557e0 / 0x1055820) [G]: enter: speed, step, vy = 0, +0x524 |= 0x100; no move in state 16;
the collision query still runs. exit: +0x320 = 0, +0x324 = 0, +0x524 &= ~0x100. Checked for held updates: the
checker runs claw.h's `claw_update` (claw filled from its dump; the track target found by trying the four corners
against the claw's next anchor) to put the item at hand + (0, comp+0x20) before the item's update, steps the item from
there with **its previous place (+0x304/+0x308) still the place at the end of the last frame** (so a held spring
lowered onto the floor lands and is held by the note block), and then applies the claw's pass 2: `y = (y - off20) +
off20`. The let-go and WaitInAir (checked since, see "Where it stands"): `item_ev_claw_release` (only for an item still in
state 16: one thrown out of the hand by a carrier is already in state 12 and only the claw's side happens) and
`item_held_exec`. State 16's exit calls "box on" (P-switch). Not modelled: a claw's first update (claw_init).

**The start of a dropped item** [C], checked (`item_drop_init`, exact for all 14 dropped items of the five trials): at
rest on its ?-block on 2197 and 2198, falling on 2199, the block's upward 3.0 on 2200; from 2201 the model runs it. A
spring then hits the solid row 125 (+0x658 = 0x1000000 only: a solid tile's ceiling does not set bit 25; the chamber's
one-way rows 98, 99 give 0x3000000) and falls; a P-switch rises to about 1974. The direction +0x26c is set before 2197
by a rule not read (an argument).

**Tiles** [C] (the checker's `chamber_tiles`): walls x <= 2 and x >= 24 to row 97, the note-block floor (row 83), the
one-way rows 98, 99 (x 4..22); from row 98 up, columns x <= 3 and x >= 23 solid (not x 23, 24 in rows 119..122), and
row 125 and above solid (the ceiling over the springs' blocks). The left column's sensor touches the face at x = 64
down to row 98 (wall flag 0x1000 all the way: checked).

## The P-switch's solid box: when it is registered [G] (read: main+0x135df60, 0x135e180, 0x1372e70, 0x136fdb0; checked)

**The box at actor+0xdb8 (x - 8 .. x + 8, y .. y + 16, solid on all four faces) is registered exactly while the mode
of the P-switch's object at +0x6e8 (`*(actor+0x6e8) + 0x148` = actor+0x19a0) is 0.** Seen on every P-switch update
of the four trials with P-switches (19,140 updates): mode 0 at the end of an update <=> box +0x2e0 = 6 and the box in
step with the P-switch; on the update the mode goes 0 -> 1 the box's +0x2e0 is 2 and it is left where it was; while
the mode is 1, +0x2e0 = 0 (the box stays wherever it was last put). The top (actor+0x1278) is registered throughout.

The mode changes in the state's update (before the move, so it uses the contact flags +0x658 of the previous update):

- "box off" (main+0x135df60): if mode == 0 and the timer +0xd29 == 0: +0xd29 = 4, mode = 1.
- "box on" (main+0x135e180): if mode == 1 and +0xd29 == 0: +0xd29 = 4, mode = 0.
- Both first test vtable +0x620 (main+0x13d7210: +0x16d0 < 2; +0x16d0 is 1 for a dropped P-switch, 1..4 for the
  track one). For a spring +0x620 is main+0x13b9250 (game mode 4 only): a spring never switches.
- +0xd29 counts down by one at the start of the P-switch's update (main+0x13e9040), before the base update.
- State 0 (sub-state 1, main+0x1372e70): in the air (+0x658 bit 0 clear): box off. On the ground: if (+0x658 & 0xc)
  or the chosen feet record's shape is a spring's top (attribute kind '$' = 0x24): box off, else box on.
- State 12 (main+0x136fdb0): box off when not on the ground; nothing on the ground.
- State 16: the Carried exit (main+0x136e5e0) calls box on (not checked: no dumped P-switch is let go by a claw onto
  the ground... see the claw section).
- A hit by a kind-3 collider (main+0x136b940/0x136b960) sets +0xd29 = 0.
- A dropped P-switch: box off on 2200 (mode 1, +0xd29 = 4 at the end of 2200, `item_drop_init`). So it becomes a solid
  box at the earliest 4 updates after its first landing, and stops being one 0..4 updates after it leaves the ground.

`item.h`: `box_mode`, `t_d29`, `item_box_off()`, `item_box_on()`; the checker takes a P-switch's box as registered from
the dumped mode (not from "in step" any more), and compares the model's mode with the dump (exact everywhere so far).

## The spring's own mechanism [G] (read: main+0x13b8430, 0x13b9a50, 0x13b7c20; press machine checked)

One update of a spring (main+0x13b8430), in this order:

1. its sideways push +0x17b0/+0x17b4 moves toward what the hit phase asked (+0x17a4/+0x17a8, then cleared): taken at
   once if not larger, else 1 px a update toward it (x clamped to [-4, 4]: main+0x13b8484..0x13b8494 is `fmin(a, 4)`,
   then -4 if a < -4; Ghidra shows only the lower side; **fixed 2026-11-16, acc5**: 0020083000 spring 238 at 2,813, an
   ask of 4.877, the game moves 4; 0012328046 is exact now; the same fix in `item_carry_after`, main+0x1294444, which
   bob.h already had); +0x17b0 is zeroed against a wall on that side (+0x659 bit 4 for p < 0, bit 5 for p > 0). The
   y side has no clamp (instructions read). The whole push step was checked against the instructions.
   State 0 adds it to the position (vtable +0x6b8). The ask comes from two springs overlapping (seen: two springs side
   by side on one carrier push apart by 1.22, 0.24, 0.049 ... px). `item_spring_push()`, checked; who asks how much
   (the spring-spring hit callback) is **not read**: the checker takes +0x17a4 from the dump.
2. timers (+0xd24.., +0x16a0, +0x1780..+0x1790);
3. **the rider search** (main+0x13b9a50, not in game state 15) over the things whose feet touch the spring's top
   shape: an item (actor type +0x2b8 = 0, 2, 4) with vy <= 0, or an enemy (type 3, 5) unless it rises with +0x684 ==
   -1, or +0x521 bit 2, or +0x524 & 0x10400010, or +0x32c set, or a segment test (main+0xd83ac0) between the two
   centres hits something. A new one goes into the list (+0x16e0, 20 slots, count +0x16d0) and gets the **hold**
   (its vtable +0x1c0 = main+0x128c920: +0x524 |= 0x80000, +0x658 |= 7, +0x688 = 30) unless its +0x1d0 says it is
   held already. So the hold comes in the spring's update: before the rider's own update when the spring is earlier
   in the frame (lower y), which is the usual case.
4. +0x520 bit 0 = (machine state == 2 or the list not empty);
5. **the press machine** (+0x17d8, state +0x17e0): idle (1) -> pressed (2) on the update the list becomes non-empty
   (the new state does not run that update: press stays 0). Pressed (main+0x13b7c20), with phase +0x16a4:
   0: press +0x16ac += 1; at 4: press = 4, phase 1, wait +0x16a8 = 5. 1: wait -= 1; when it reaches 0 (or was 0):
   phase 2, **launch flag +0x16d8 = 1**. 2: press -= 1; at 0: phase 0, launch flag 0, press 0, back to idle.
   Seen (0000000001, spring 108): rider found on 2487; press 1, 2, 3 on 2488..2490; 4 with wait 5 on 2491; wait 4..1 on
   2492..2495; on 2496 the flag is set with press still 4; press 3, 2, 1 on 2497..2499 (flag still 1); idle on 2500.
   `item_spring_press(it, found)`: checked on every spring update of the six trials (fed with the number of riders
   the game's search found, from the dump).
6. the top's segment y = 12.5 - press (shape offset -press), then the base update (state, move, collision);
7. **the throw** (after the base update): if the launch flag is set, every rider in the list is thrown and the list
   emptied (count kept in +0x16d4): a rider of kind +0x2b8 0 or 4 gets vy = 5.5, or 2.75 if main+0x13b9dc0 finds a
   ceiling less than 15 px over the spring (**none here**: springs, P-switches and coins are kind 5, Bob-ombs 3, so an
   item's vy comes only from +0x1c8 and a let-go item keeps its vy; mach3, chamber.md); then the rider's vtable +0x1c8 (main+0x128c950: only with +0x524 bit 19:
   vy = the actor's parameter (5.5 for the Bob-omb), +0x524 bits 19, 20 cleared, +0x528 |= 0x4000, +0x658 &= ~0x1cf,
   +0x660 |= 7) if the rider's y is above the spring's, else +0x1d8 (let go). Without the flag the riders are let go
   only when the spring's own condition says so (its +0x6e8 object missing or in mode 2, +0x530 bit 0 clear, +0x521
   bit 2 or +0x31c set; not seen).

**Hold and launch in one update (the Bob-omb part's question):** a rider that the search finds while the launch flag
is set is held in step 3 and thrown in step 7 of the same update. The flag is set from the update the wait ends
(press still 4: the only update with press 4 and the flag) through the updates with press 3, 2, 1; it is clear again on
the update press reaches 0. So "a spring in that condition" = machine state 2, phase 2 (or phase 1 with wait 1 at the
start of its update), press 4, 3, 2 or 1 at the end of the update. The case at update 2779 of 0000000001 and
0000441002 (spring 238, state 12) is exactly the first such update: its flag goes to 1 on 2779 with press 4. Nothing
about the spring's state 12 matters there.

`item_spring_throw()` empties the list; who the riders are, the hold and the throw's effect on each rider are the
chamber simulator's to call (bob.h `bob_ev_spring_hold/launch` for a Bob-omb; for an item: hold = +0x524 |= 0x80000,
+0x658 |= 7, +0x688 = 30; throw = vy 5.5 or 2.75 then +0x1c8 / +0x1d8 as above). The checker applies an item rider's
hold / throw from the dump's +0x524 bit 19; the search's choice is not modelled.

**+0x17ac is written at the end of the spring's own update (acc9; read main+0x13b8430 decompile l. 570-610).** After the
base update and the throw: `+0x17ac = 0`; if +0x658 bit 0: `+0x17ac = 1`, then 0 again when the chosen feet record
(collision object +0x3e0 slot, record +0x890) is valid with a live handle and its shape's owner is of class
main+0x2869eb8 (a spring's top). It is a value of that moment, not of the frame's end: actors updating later may still
change +0x658 (here spring 112's release of a held rider clears 229's +0x658 bits after 229's update). chamber.h keeps
it (`ChItem.a17ac`, `CH_17AC_END`) and the hit phase's spring-spring push reads it. 0200281907 at 4,442 (springs 229
and 124 side by side push apart in the game) and 0428780901 (spring 108 riding P-switch 176 from 3,921: "a step short
by 0.2, 0.04 ...": it was this push) are exact.

## Bouncing off an enemy [G] (read: main+0x135d100, 0x135ba30, 0x135c250; effect checked, decision not modelled)

In the hit phase an item's collider +0x2488 (P-switch: centre (x, y + 8), half (8, 7), kind 19, mask 0x1e8900f,
callback main+0x136b060 = 0x13ea980; spring +0x24f8: centre (x, y + 6), half (8, 4), mask 0x168900f, callback
main+0x136a850) pairs with an enemy's (Bob-omb +0x1748: centre (x, y + 8), half (8, 8), kind 3). The callback goes to
main+0x135d100, which only acts while the P-switch's box is off (`box_mode` 1, i.e. in the air) and the item is not
below the enemy, then vtable +0x680 / +0x688 -> +0x690 = main+0x135ba30, which compares the overlap of the two boxes in
x and y (half of each):

- overlap more sideways (|ox| <= |oy|), |ox| >= 0.5, the enemy's +0x2e0 == 0: main+0x135c250, then **vy = 0.8** and the
  enemy's +0x2e0 = 15;
- else (unless oy < 0 and |oy| < 5): main+0x135c250 (with w1 = 0) and, if the enemy's +0x2e0 was 0, it becomes 25.

main+0x135c250(item, enemy_x, strong, keep_fall): nothing in states 11, 13; `+0x274 = (item.x < enemy_x ? -1 : 1) *
(strong ? 1.75 : 0.8)`; `vy = 1.75` (or min(vy, 0) with keep_fall); +0x688 = 30; +0xd68 = 0. Seen: vy 1.75 and speed
+-0.8 when a P-switch falls on a parachuting Bob-omb (repeated every update while it rests on the parachute: the
Bob-omb's +0x2e0 does not stop the vertical path), vy 0.8 and speed +-0.8 from the side path. In state 0 in the air
the speed then carries the item sideways (state 0 zeroes it only on the ground).

`item_ev_enemy_bounce()`; the checker applies it from the dump (+0x688 == 30 without +0x524 bit 19) after the step.
**Gap:** which pairs, which path and the strong / keep_fall flags (main+0x135d100's conditions, the enemy's +0x2e0
timer) are not modelled; the simulator must evaluate the item-enemy box pairs at the end of each frame.

## The ride step: FOUND (2026-11-16): main+0xe2c870, see solid.md "Riding"

The step is computed by the top's own update from the rider's last feet hit point and added to the rider's
+0x254/+0x258, which its preExecute adds to x, y. item.h uses `solid_top_ride(top, it->gx, it->gy)`; the checker
fills gx, gy from the chosen feet record's +0xc/+0x10. Settled with it: item 108 at 2,366 (0000000001, 1001000041),
and in bob_check Bob-ombs 225 of 0000000000 (claw-held spring), 225 of 0000080000 (sliding P-switch). The table and
fit below are kept as history.

### (history) which segment end (2026-11-15; a fit)

`simwork/item/rideforms.py` takes the ride step the game applied (core+0x308 x - +0x304 x - vx) for every item and
Bob-omb whose last chosen feet record was another actor's top (all six trials, about 37,000 rides) and tries the
float forms (P1 + e) - (P0 + e) with e = the segment's left end (L), right end (R), and P1 - P0 (P). In most rides
they agree; in the 107 where they do not, the choice of end that fits is:

| Criterion for "left end" | agrees | disagrees |
|---|---|---|
| rider x at its last update < shape x at its last update (solid.h's `solid_top_dx_at` now) | 103 | 4 |
| rider's x after its own move this update (x0 + vx) < shape x at its last update | 105 | 2 |
| (x0 + vx + P) < shape x now | 105 | 2 |

The two that no criterion fits are Bob-omb 225 of 0000080000 at 4,578 and 4,580 on a P-switch moving right
(rider right of it, the left end or P fits). Not applied: it is a fit, not the game's code, and putting it in
item.h alone (with last update's vx) changed one update (item 108 at 2,366 is then exact and differs a few updates
later). Where the game computes the ride: not before the move in main+0x1290e30 (its own carried step, collision
object +0x1074, is 0 here); the core's query main+0xe19390 has last update's records (core+0xa08..) with the hit point
and segment index, which is where a ride along the shape would be computed; not read yet.

## A claw's take turns a P-switch's box on (2026-11-16; seen on every dumped take in cls3d, checked)

On the update a claw takes a P-switch (state 0 -> 16) its box mode goes 1 -> 0 with +0xd29 = 4 (3 after its own
countdown), i.e. "box on" is called at the take (`item_ev_claw_take` now calls `item_box_on`); so a held P-switch is
solid, which chamber.h had added as CH_HELD_BOX. Settles the shared cause of cls3d 0004300400 (item 168) and
0080902001 (item 134) at 3,350, both near claw 228's held P-switch 180, and the one-step box_mode mismatches at takes
(0004300400 178 at 2,376, 180 at 2,937, 0042010080 170 at 3,856, 0400002100 152 at 2,889, 1402000004 148, 152).
Where in the state change the call is was not read.

**(acc8, read)** Where: the state-16 object (vtable main+0x29332a8) has P-switch overrides in slots +0x28 and +0x40;
by the layout of state 0's object (+0x28 = 0x1372790 its enter, +0x40 = 0x1372bc0 its exit) these are the state's
**enter** and **exit**. The enter, main+0x136e5e0: with the version level >= 3 and the actor a P-switch, box on
(main+0x135e180, which does nothing while +0xd29 > 0), then the base enter 0x10553d0. The exit, main+0x136e6a0: the base
exit 0x10554c0 and the P-switch's vtable +0x5c0 = 0x13e91f0 -> +0x658 = 0x13d7240, an animation; **no box change**. So
a P-switch taken while +0xd29 > 0 stays boxless while held (000c220001 P-switch 178: its box went off on the note
block's launch at 3,866, the claw took it at 3,868, game box +0x2e0 = 0 to 3,878, and the carrier's throw out of the
hand at 3,878 does not turn it on). item.h no longer calls box on in `item_exit_state` (it was read as the exit), and
chamber.h's `CH_HELD_BOX` (a fit: "a held P-switch has its box on") is 0.

## A head bump passed down a stack (2026-11-16; read main+0x12941e0 -> main+0xd81e60; checked on cls40 0010000202)

After its query an actor whose head hit (core+0x2b8 & 0x402000) and whose chosen feet record is another actor's top
(attribute low byte 0, 0x10, 0x20 or 0x24; for 0x200000-type tops only owners of profile 48..53) calls main+0xd81e60
on that owner: if the owner's head (y + head c) is below the bumper's and its vy > 0, vy = 0 (an enemy only without
+0x524 & 0x4000010), then the same down the stack (stopping when an owner did not move up and its +0x258 < 0). Boxes count (a P-switch box's attribute 0x100000 has low byte 0 and is not of the 0x200000 type, so no profile test).
So a
P-switch rising with a spring on its top stops when the spring's head meets the ceiling (cls40 0010000202 and
0010400008 at 2,209: the game's P-switch vy 0 at y 1,971.5). The owner has already updated (it is lower), so the
caller applies it after the bumper's update: item.h `item_bumps_below(bumper)` (head hit, standing on a top, not a
box) and `item_stack_bump(owner, bumper y + head)`. item_check applies it from the dump's bumpers; **chamber.h has to
call it** (owner = on_id, a spring or P-switch, top or box) and go on down the chain: from each owner whose head is
below the previous head and that did not (stand still or sink with +0x258 < 0), to its own feet owner. item_check
applies the chain from the dump. Also settles **0110820000 P-switch 156 at 4,431** (spring 229 on P-switch 164's box
hits the ceiling; 164 stands on 156's top; 156's vy goes to 0): with it every item of the six trials is exact
free-running to 4930. Not modelled: Bob-omb bumpers (their vtable +0x348 not read).

**The caller's head-owner test (acc9, 2026-11-16; read main+0x12941e0 decompile l. 333-378).** Before calling
main+0xd81e60 the caller looks at the bumper's chosen head record (core+0x6f8 + 0x38 core[0x3cc], valid, live handle):
its shape's owner (+0x278) -> vtable +0x178 -> that owner's core; when the owner's chosen feet record (core+0x880 + 0x38
core[0x3d0], valid, live handle) is on a shape whose owner is the bumper (core+0x188), there is no bump. So an item
that hits its head on something standing on it does not stop the stack under it. 0420381901 at 3,895 (0x5800 dump
`runs/acc9e_trace`): P-switch 162 rides spring 181 up, its head record is spring 180's shape, 180 stands on 162 (its
feet record still names 162's shape: 180 updates after 162); the game's 181 keeps vy 5.3125. chamber.h
`ch_head_owner_on_me` (`CH_BUMP_HEADOWN`), `Item.hown` (the query's hit_owner[2]); the owner's record is its on_id as
its latest query left it.

## A thrown item's bounce on landing: the carried step, not the ride (2026-11-16; read main+0x1052380; checked)

SideBound's exec bounces a thrown item that lands (+0x658 & 0xd = 1, vy <= 0): vy = +0x668 * -0.5 (if >= 0.1875) when
**the collision object's carried y step +0x1078 >= 0** (main+0x1079d00 copies it from +0x320 when +0x107c bit 0; 0 in
70,332 of 70,346 dumped updates), else vy = 0. item.h had compared the ride step (the top's y step) instead, so a
thrown spring landing on a sinking top (a claw-held P-switch) stuck to it. Settles cls3d 0004300400 / 2000222001 /
0400201101 (spring 229 on claw-held P-switch 178 at 2,391), 0048012001 (166 at 3,435), 0c40002000 (152 at 2,730),
0800000431 (150 at 3,295, now exact), cls40 0004200002, 0080010001 (now exact), 0140000020. bob.h already had it.

## The enemy's +0x2e0 timer (for hit_item_enemy) [seen]

Set by a P-switch's bounce off it in the hit phase (side 15; top 25 when it was 0: main+0x135ba30), counted down by
one in every update of the enemy (25, 24 .. 1, 0 in every dumped case), stays 0. bob.h now keeps it (`Bob.t2e0`,
`bob_ev_item_bounce`); bob_check compares it (exact).

## Note blocks [G] (bob.h's model, checked through the items too)

An item lands on a note block exactly as a Bob-omb does (bob.md "Note blocks"): the hold (+0x1f0 = 0x128cd40) and the
launch (+0x1f8 = 0x128cd80, a thunk of the Bob-omb's 0x1290900: vy 5.7, +0x2bc = 5, +0x528 |= 0x4000) are the same
code. `item_note_hold/launch/release` call into one `BobBlocks` shared with the Bob-ombs; an item's rider bit is the
caller's (the checker uses bits 8..). The checker's shadow blocks are fed by every actor's landings from the dump
(y == 1344 with +0x658 bit 0, held or not), the stepped item's own from the model. A held item (state 16) lowered onto
a note block is held and launched like any other.

## The ride on a sliding P-switch: a few ulps [G] (seen; shared with bob.md's gap)

An item standing on a P-switch that slides (after a bounce off a Bob-omb: speed 0.8) moves by -0.80000305 and
-0.7999954 in turn where the P-switch's x moves by -0.79999924 each update (0000080000, spring 229 on P-switch 181,
2677..2681; also 0110820000 229 at 2815, 1001000041 229 at 3516). The P-switch's shape position (+0x290 -> actor+0x1960,
+0x298 -> +0x196c) equals its +0x230 exactly, so the step is not from another copy of the position; rider + step,
rider - P_old + P_new, the vx, +0x560, and following the segment by its parameter all round the same way and give the
other value. Where the game adds the ride step is not found (solid.md: "where in the code: not found"; core+0x308 shows
it is before the sensors are cast). Gap: one ulp a update in x while riding a moving P-switch.

## Wanted from solid.h (and bob.h)

- A sensor that a moving side face (a carrier's) comes onto is not pushed by the game (1001000041 229 at 4,503).
- bob.h `bob_block_touch_at`: a rider registered the update before and set off again by its own touch at a = 14
  is launched by the game (`launch` reaches it; with +0x658 bit 3 clear at that moment the launch only clears +0x524
  bit 20). Two items show it (0000000001 229 at 2,700, 0000441002 238 at 4,405).

- Done in solid.h (2026-11-15, now mine): the sensor flags (`SolidSensors.flags`), the side margin by the sensor's
  own move, the exact ceiling touch; item_collide's work-arounds are gone.

- Nothing else so far; `item.h` zeroes the new crush / odx / ody fields (the checker does: items are not squashed in
  the model; whether an item can be squashed is not looked at).

## Gaps (what the simulator must refuse or take from elsewhere)

- Hit-phase decisions: the carrier's throw of an item (when; bob.md has the carrier's refusal conditions), the
  bounce off an enemy (main+0x135d100's conditions, the enemy's +0x2e0), the spring-spring push amount (+0x17a4: the
  springs' mutual hit callback, not read), the spring's rider search (who is found: needs the frame's feet records of
  the others), the spring's let-go without a throw (not seen).
- The claw's let-go (item side) and WaitInAir; a claw's first update.
- The ride on a sliding P-switch (ulps) and a held item on a carrier's top.
- The direction of a dropped item at 2197.
- Items dying (state 4) before 4930: not seen in the six trials.
- The one-way column at x = 64 (rows 83..88) against an item: not met in the checked updates (no mismatch seen there).

## Update order [G] (read: main+0xd5f140 and main+0xd5f1f0; checked)

The order of the records in a `.mem` file (creation order) is **not** the update order.

1. The actor manager keeps its list **sorted by profile id, ascending; within one profile the newest actor comes
   first** (main+0xd5f140 inserts a new actor in front of the first entry whose profile id is not smaller).
   So the base order in the chamber is: claws 28 (237, then 228), note-block bounces 36 (newest first), the winged
   hard block 40, springs 48 (238, 229, then the dropped ones from the highest serial down), P-switches 49 (251,
   then dropped ones, highest serial first), Muncher 67, carriers 70 (260, 258), Mario 83, Bob-ombs 136 (225 down to
   221), lava bubbles 185.
2. Each frame that list is copied into a second one (main+0xd5f1f0), and **actors of profiles 48..74 (springs,
   P-switches, Muncher, carriers) are sorted into it by their y at the start of the frame, lowest first** (key =
   vtable +0x118 = main+0x8d8930 = +0x234). Exactly: entries are taken in the base order; a sortable one is put in
   front of the first sortable entry already there whose y is strictly greater, otherwise at the end; any other
   actor is put at the end. Then every entry runs vtable +0x40, +0x48 (the update), +0x58, one actor completely
   before the next.

So within a frame: **claws, then note-block bounces, then all items and carriers from the lowest to the highest
(equal y: springs before P-switches before carriers, newer before older), then the Bob-ombs 225, 224, 223, 222, 221.**
Consequences checked on the dumps: a spring held by a claw is at claw position + (0, -22) of the *same* update; a
P-switch that lands on a spring below it sits at the spring's new y + 13.5 of the same update; a note block's launch
(written by the bounce actor) is already in the item's vy when the item moves that update.
**The sorted mode is on in these trials** (settled 2026-11-14 with the item checker: with the frame's items and
carriers in ascending y the one-step counts are those in the table above; with the plain base order (profile, newest
first) they fall to 4773 / 5308, 6325 / 8036, 5840 / 8032, 13770 / 16229, 13482 / 16222, 11404 / 16228: an item riding
a carrier takes the carrier's step of the same frame, which needs the carrier (profile 70) to update before the item
(48, 49), and that only happens by y). claw.md's open question "sorted mode on or off" is answered: on.
(A list of profile ids at manager+0x150 can move actors to another place; not looked at, the count is probably 0.)

## What an item is (read)

Spring vtable main+0x293c1a0, P-switch main+0x29400f8; both derive from an item base (main+0x135a...0x135e...) on the
enemy base that the Bob-omb also uses. Per update: spring main+0x13b8430, P-switch main+0x13e9040; both call the
enemy base update main+0x128acc0, which runs timers, runs the movement main+0x1290e30, and at its end hands the new
position to the object at +0x6e8 (vtable +0x18). (Correction: main+0x136baf0 / 0x136bc50 unregister and register the
item's **hit colliders** (the hit component at +0x6b0: the claw sensor among them), not its solid shapes. 0x136bc50
registers the claw sensor (holder+0x1e8) only when: not game mode 4, vtable +0x4e0 (main+0x10780a0) true, +0x521 bit 2
and +0x52a bit 3 clear, state not 3, 7, 14, 15, 16, and holder+0x2a4 == 0 (cleared by the Carried and WaitInAir
exits); it does nothing at all while +0x52a bit 4 is set. Read only.) Inside main+0x1290e30:

1. the state machine at +0x3f8 (state id +0x400, updates in the state +0x404, previous state +0x408) runs the current
   state's function (its state object is at `*(actor + 0x440 + 8 * id)`, update = that object's vtable +0x30);
2. the move: speed, gravity, position (below);
3. the collision with the course and with other actors' solid shapes: main+0x12941e0 -> main+0x1079e20 -> main+0xe19390;
4. the state's after-collision hook (state object vtable +0x38), the crush test, the off-screen test.

States seen for an item: **0** loose (the normal one; sub-state machine at state object +0x20), **12** knocked away
(by a carrier's side, see below), **16** held by a claw, **4** dying, 9 (the state before the first, +0x408 = 9).
**The track P-switch is in state 14** from its creation to 4930 and never in another: that is how to tell it from a
dropped one (also: serial 251 in every trial, created at 2302 at (26.5, 87)).

Fields (float unless said): +0x230 x, +0x234 y, +0x23c vx, +0x240 vy, +0x26c direction (u32: 0 right, 1 left; sign
table {1, -1} at main+0x2319ae8), +0x274 sideways speed (signed), +0x278 the speed it moves toward, +0x27c fall
limit (-4 always), +0x280 gravity (-0.1875 always), +0x284 the step of the speed per update, +0x304/+0x308 position
before this update's move, +0x320 a sideways speed kept after leaving a moving thing, +0x520/+0x524/+0x528/+0x52c/+0x530
flag words, +0x658 contact flags of this update (u64), +0x660 of the previous one, +0x668 vy at the moment of landing,
+0x66c vy at the moment of hitting a ceiling, +0x2bc a small timer, +0x650 -> collision object, +0x6b0 -> the item's
own solid shapes, +0x6e8 -> "carry" object.

Contact flags (+0x658; read in main+0x1079e20): bit 0 on ground; bit 1 the ground is another actor's shape; bit 2/3
kinds of that ground; bit 8 set with bits 1, 6 or 7; bit 12 (0x1000) wall at the left sensor, bit 13 (0x2000) wall at
the right sensor, bit 14 (0x4000) that wall is in the direction of vx (the "hit a wall" flag the states turn round
on); bit 18 (0x40000) seen on the update a carrier's side knocks the item away; bit 24 (0x1000000) ceiling.
On landing: +0x668 = vy, then vy = 0. On a ceiling: +0x66c = vy, then vy = 0 if it was > 0.

Sensors: see "What item.h has" (the P-switch is kind 2: head 10, sides 5..8).

The collision core (main+0xe19390) casts each sensor from its place before the move to its place after it (rays of
the sensor's middle, started 0.02 back, main+0xe1cd80 -> main+0xe21740) against the shapes registered in each 16 px
cell: fixed tiles and other actors' shapes alike. Order: feet and head, then the sides (the one in the direction of
travel first), then feet and head again. A sensor that only touches a face (item at x = 72 beside the wall face at
x = 64) sets the wall flag without moving the item. Both tiles under the feet sensor count: a spring landing at
x = 126.28 set off the note blocks of tiles 7 and 8.

## The shapes an item presents to others [G] (solid.md's table; registration read / checked here)

- Spring: its top (actor+0x1278, class A'): one segment (-8, 13.5) -> (8, 13.5), feet only, offset (0, -press), so the
  top is at y + 13.5 - press; margin 4; attribute 0x8200024 (kind '$' = 0x24, which the margin test and the item's
  state 0 look at). Registered throughout (+0x2e0 = 6 in every dumped update). Its segment is rewritten each update
  before the base update (12.5 - press) and the offset -press set; a rider sees the press of the spring's own update
  when the spring is earlier in the frame. Its box at +0xdb8 (x -+ 8, y .. y + 15, attribute 0x25) is ignored by every
  sensor ((attribute & 0x700000) == 0): not a solid shape.
- P-switch: its top (actor+0x1278): (-8, 0) -> (8, 0) with offset (0, 16), feet only, margin 4, attribute 0x200000;
  registered throughout (solid.md saw +0x2e0 = 0 at times: that was the box's field). Its box (actor+0xdb8, class B,
  x -+ 8, y .. y + 16, attribute 0x100000, solid on all four faces and a crusher on all four): registered exactly while
  the box mode is 0 (section above), at its place of that update; previous box = its place at its previous
  registration.
- What an owner hands to `solid.h` is its shape as its own update of this frame left it if it comes earlier in the
  frame (lower y), else as the last frame left it (the checker's `build_shapes`).

## Read 2026-11-16 (the inventory pass; functions under their addresses, status in functions.tsv)

- **Hit colliders every update** [G]: the enemy base unregisters the item's colliders at the start of its update
  (main+0x128af18 -> vtable +0 = 0x136baf0) and registers them again after its query (0x1292f28 -> 0x136bc50), so an
  item's colliders are re-appended to the hit manager's list in update order every frame (hit.md "The order of the
  pairs").
- **+0x530 bit 5** [G]: copied at the start of the enemy base update (main+0x128ad48..) from the +0x6e8 object's
  flags +0x120 bit 7, which main+0x107cbc0 sets when an enemy-class rider of one of the item's shapes has an object
  of mode 0 (main+0x1380320): a spring, or a P-switch with its box on (Bob-ombs have no object). chamber.h `srode`
  now uses this (was "a spring stood on it"). Bits 1..4 of +0x530 are copied the same way from +0x120 bits 3..6.
- **The P-switch's update** main+0x13e9040: byte timers +0xd24, d25, d26, d29, d60, d28, d27 count down (all but
  d29 are 0 in every dumped update; d25 is read by the bounce test, the model takes 0), main+0x135da00 (a stuck
  flag +0xd67: 0 throughout), the base update, its machine +0x16c8 (0x8b9490), +0xd61 / +0x16b8 / +0x16ba cleared.
  main+0x13e9680 (its +0x58 side): +0x16b8 set -> machine state 2 (the press); only the track P-switch fires, at 4930.
- **Sensor setup** main+0x135e490 each update: the table main+0x23cef60 by kind (item_sensors); not modelled, unused
  here: +0x524 bit 15 (another table), bit 21 (x2), +0x528 bit 2 (head one lower), +0x527 bits 0..2 (sensors off).
- **Box switch** main+0x136ef10: on/off chosen by +0x533 bit 3 (same code as 0x135e180 / 0x135df60); item.h keeps
  deciding from the ground flags (exact on every dump); the writer of +0x533 bit 3 is not traced.
- Open: the direction +0x26c of a dropped item at 2197 (an argument of its creation, not traced); the Carried exit
  main+0x136e5e0 beyond "box on"; the P-switch's callback with a spring partner (hit.md).

## The P-switch press: cannot happen in the chamber [G, read 2026-11-16: main+0x13e9cd0 to the end, 0x13e9680]

The P-switch's top owner callback (riders' contacts) presses it (+0x16b8 = 1; its +0x58 side main+0x13e9680 then
switches its machine +0x16c8 to state 2: the flip) only when: +0x264 == 0, its machine +0x16d0 == 1 (idle), +0x16b8
== 0, the contact filter main+0x135d8f0 is false, and either the rider is a player (+0x2b8 == 1, and +0xd27 == 0)
or the rider's collision core has attribute bit 21 (core+0x3b8, byte +0x3ba bit 5). Every other rider is only added
to a rider list (+0xd30, at most +0xd34). The chamber's riders never have bit 21: in the dumps core+0x3b8 is 0x6000000
(P-switch, Bob-omb), 0x86000000 (spring) or 0 (Bob-omb); the item and Bob-omb sensor setup (main+0x135e490,
0x135e3a0, 0x1078ab0) sets bits 20 and 31 but not 21; the only writes of bit 21 to +0x3b8 in the image (main+0x13b501c,
0x13b502c) are in code of an object with its core at +0xa38 that no chamber actor enters. Mario stands at (8, 1408),
outside the chamber. So no dropped P-switch is pressed before 4,930, whatever the input.

## The loose coin, profile 75 (2026-11-15, coin round: PORTED; `item.h` item_coin_*, chamber.h ch_coin_*)

**Checked:** `coin_check.c` (one-step and free-running, against `runs/coinL_trace/` (coins at 0x3400 bytes:
0200100408, 0040220800, 002a01110f) with the other actors from `runs/hit2coin_trace/`): **every update of all 6
coins exact one-step and free-running to their end** (1,509 updates: x, y, vx, vy, speed, target, gravity, state,
+0x524, +0x658, direction, +0x11e0, life), including the random draws, two spring launches, carrier throws, note-block
holds and launches, and the squash of 340 (0040220800 at 2,878).

    cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/coin/coin_check levels/3V8-C74-BMF/sim/coin_check.c -lm
    extracted/levels/3V8-C74-BMF/simwork/coin/coin_check [-v N] 0200100408 0040220800 002a01110f

**What it is** [read]: an enemy-base actor (class 0x2853080 and the enemy 0x2852768; vtable main+0x2930180, object
0x12d0 bytes, constructor main+0x135e980, profile table main+0xaf8838 for 0x4b..0x4e). Its own hit component
(main+0x1360380, on the enemy's 0x12079a0), its own state-0 sub-state (vtable main+0x29313a0: enter 0x13698e0,
update 0x1369b70), the enemy's SideBound (0x1052380 = item_bound_exec) as state 12, state 4 dying.

**Creation** [read in part]: the explosion's start (main+0x1081e20) hits the tiles round the dead Bob-omb's centre in
this order: a 3 x 3 box (main+0xe22210; within it rows from the top, columns from the left: seen in the serials of
four explosions), then the segment (0, +2)..(0, -2), then (-2, 0)..(+2, 0). Each coin tile hit becomes a coin actor
(the code between the tile hit and the actor: not read) at x = tile * 16 + 8, y = tile * 16, vy 0.8, gravity -0.14,
fall limit -8, target speed 4, step 0, state 0, +0x520 0x80000018, +0x524 4, life 300 (create main+0x135f170). It
exists from the frame of the death (dump label) and updates from the next. **Each coin draws 4 numbers of the
gameplay random generator as it is made**: 3 in the enemy base's create main+0x1286ee0 (read: timers / presentation),
and a 4th whose top bit is its direction +0x26c (1 = left) (seen in 11 of 11 coins; where it is drawn: not found).

**The gameplay random generator** [read + checked]: sead::Random (xorshift128, main+0x29a150) at
`*(*(*(actor+0x48)+0x140)+0x100)+8` (= 0x72db546cf8, the trial hooks' LOCK_TRIAL_RNG). Its state at the oracle's fork
is `CH_RNG0` in chamber.h: the heap dump `runs/heap1_trace/heap_2400.bin` (trial 0000000000@901: the last trial of that
run wrote the dump) stepped back 901 times; nothing else in a trial draws from it (the coins' draws in 5 trials are
exactly 4 per coin made + 1 per first landing, in frame order). The Bob-ombs' 0x130ecf0 draws from another generator
(main+0x2a24fe0 -> 0x7242000538). **Consequence for hand play**: a coin's speed and direction depend on the
generator, which in a real run is not the oracle's; a trial with a coin is only as good as that state.

**One update** (main+0x135f740, after every item and carrier: profile 75 is not y-sorted; coins newest first, before
the Bob-ombs): the enemy base (timers, state, the move = item_integrate, the collision), then the life.
- State 0 (main+0x1369b70 -> 0x13a23b0(actor, 0, 1, &cnt)), with the contact flags of its last update: on the ground,
  cnt > 2: speed = +0x11e0; else cnt + 1, vy = 2.0 / 1.0 / 0 for cnt 1 / 2 / 3 unless +0x658 & 0x40c (on a spring's
  hold or a note block's), speed * 0.5. A ceiling: vy = -2. A wall in its way: speed and +0x11e0 negated. +0x52a bit 3:
  speed, +0x11e0 0, cnt 3. Then on the ground with cnt == 1 (its first landing): one draw u, speed = +-(((u >> 9 as
  the mantissa of [1, 2)) - 1) * 0.31 + 0.35), negative when facing left.
- State 0 entered from 12 (SideBound's end): cnt 3, gravity -0.14, target 4, fall limit -8, speed, vy, +0x11e0 0
  (enter main+0x13698e0 for cnt; the other values seen).
- Life +0x1218: 300 at the start, down by one each update; the update that takes it from 1 to 0 asks for the delete
  (+0x52 = 1): the coin is out before that frame's hit phase. (Below 181 it blinks: presentation.)
- Sensors (collision object +0x1050, dumps): feet {-2.8, 2.8} at y + 1, head {-2.8, 2.8} at y + 15.9, side points at
  x -+ 6, y + 8; attribute flags 0x6000000; mask words 0, so carriers' sides do stop it (item_collide's refusal is the
  items'). solid.h's feet are at y + 0, so the coin's query runs 1 px up (`item_coin_collide`); it rests 1 px into a
  floor (y 1343 on the note blocks, carrier top - 1).
- Squash: solid.h's solid_squash, as a Bob-omb: the coin dies (state 4) and is out (340 of 0040220800, pushed into the
  left wall at x 54 by something moving).

**What it does to and takes from the others** [read: collider masks; checked: coin_check]:
- Hit collider actor+0x18b8: offset (0, 8), half 7 x 7, kind 13, mask 0x40900a, flags 8 (list +0x28: tested after
  the main list), callback main+0x136b9a0 (acts only on a partner of second kind 10: never here). The second collider
  (+0x1d20, mask 0x400000, no callback) and no claw sensor. Of the chamber's colliders **only the carriers' side**
  (kind 15, mask with bit 13) pairs with it: Bob-ombs (mask 0x1c8d04f), their explosions (0x10200cf), springs and
  P-switches (kind 19, not in its mask), the claws (no sensor) never do. So no claw takes a coin, no P-switch bounces
  off one, no Bob-omb touches one, no explosion knocks one out.
- A carrier throws it (vtable +0x1e8 = main+0x135fed0: main+0x128cae0's test, and not in state 14 or with +0x658 bit
  34; +0x1e0 = main+0x135fdc0: +0x11e0 = -+0.34, then the enemy's SideBound throw as for items).
- A spring takes it as a rider (type 5, an enemy: refused while rising, +0x520 bit 10, +0x524 & 0x10400010) and holds
  it; its throw is the enemy's +0x1c8 (main+0x128c950: vy = the parameter table's +0xd10 = **4.6**, read in the heap
  dump), above the spring, else let go. Its count presses the spring (002a01110f at 4,043).
- Note blocks: hold as the items (+0x1f0), launch +0x1f8 = main+0x1290900 with vy = table +0xd80 = **4.6**.
- It presents no solid shape: nothing stands on it, nothing is stopped by it.

**Creation, read 2026-11-15 (mach2)** (binary): the explosion's start main+0x1081e20 (Bob-omb not big, not from state 8)
takes the point p = (x + 0x2f8, y + 0x2fc) = (x, y + 8), c = (onGrid(p.x) + 8, onGrid(p.y) + 8) (the tile's centre;
onGrid = down to a multiple of 16 for positive values), and calls main+0xe22210(from, to, all = 1, angle 0) three times:
(c.x - 16, c.y + 16) -> (c.x + 16, c.y - 16), (c.x, c.y + 32) -> (c.x, c.y - 32), (c.x - 32, c.y) -> (c.x + 32, c.y).
main+0xe22210 walks its box from `from` in steps of 8, **x inside y** (so rows from the top, columns from the left;
each 16-px tile is met by up to four points, the first of which takes the coin), looks each point up in the collision
grid and, for a tile shape, calls main+0xe272a0(shape, onGrid(point), 8, 8): if the shape's class word is a coin (low
byte 5, not 0x100) the tile at point + (8, 8) becomes empty (main+0x1c9d280) and main+0x13a0e90 spawns a coin
(profile 75, spawn kind 9) at (point.x + 8, point.y + 8 - 8). That is exactly chamber.h's `ch_coin_spawn` order and
place (the 3 x 3 box, then (0, +2)..(0, -2), then (-2, 0)..(+2, 0)): now read, not seen.
**The draws**: 3 in the enemy base's create (main+0x1286ee0) and **one in Fall's enter main+0x13698e0: +0x26c = w >>
31** (the "4th draw"); Fall's exec draws once more on the first landing (count 1). **Fall's enter runs again when a
carrier's SideBound ends (state 12 -> Fall)** and draws a new direction then too (binary: from 12 it stores count 3 and
falls through to the draw; only state 15 with +0xb40 <= 1 skips it). `item_coin_enter0` now does this (it did not draw
before; coin_check unchanged: 1,509 of 1,509, the three thrown coins drew the bit they had). The enter's values from
its speed slot main+0x136a020 (vtable main+0x2932a30 +0x188): +0x284 = 0, +0x11e0 = 0, +0x274 = 0, vy 0 after state 12
or 16, 0.8 for spawn kind 9 or 3, else 2.0; target 4, fall limit -8, gravity -0.14 (the values item_coin_init /
item_coin_enter0 had as seen, now read). +0x528 bit 20 is cleared.

**acc11 (2026-11-16; chamber.md "acc11 round")**: (1) a coin made inside a wall (a registered P-switch box or a tile;
not the carriers' sides, which main+0x1290160's marked probe refuses) is put in state 4 by its own create
(main+0x1286ee0's spawn check -> attack 13) and is gone two frames later: `chamber.h ch_coin_inwall`; its 4 draws happen
first. (2) An up-and-down squash with no x step draws the facing (main+0x1290e30): one more draw before a Bob-omb's
coins, and in a coin's own squash (`CH_SQUASH_DRAW`). (3) Claws take coins (state 16, for which the coin has a handler
of its own that falls back on the common one: Carried / WaitInAir as items, `item_coin_step_pre` case 16; the life +0x1218 stops while held
(+0x121c 0); back in state 0 Fall's enter draws a direction). (4) Not ported: the flip kills every loose coin
(main+0x135f740's head with +0x121d and +0xf90 bit 0); a coin born at a carrier (the side launch inside its query).

**acc12 (2026-11-16, night; chamber.md "acc12 round")**: (1) **No carrier side stops a coin**: the coin's side and head
mask words +0x398 + 0xc * dir are 0x200000 in every record after its creation one (all 10 dumped coins, coinL_trace and
runs/acc12d1_trace; main+0x1078ab0 sets them first thing in every query), so main+0xe20970 refuses the carriers' sides
(+0x268 0x500000) as for items: `ITEM_COIN_SIDES` 0 (was 1, read off the creation record). No push out of a carrier's
face (0d800a08a8 coin 426 at 3,353: 5.5 px) and no in-query launch; only the hit phase throws. (2) **The throw's
direction on equal centres** follows the pair order (hit.md "acc12"): a coin born at a carrier's x is thrown right.
(3) **The flip kills a loose coin on a remaining coin tile**: the enemy move's crush test main+0xd853f0 with the coin's
box {8, 8, 6} (one segment x - 4 .. x + 4 at y + 8), death via main+0x128d330 (chamber.h `CH_COIN_FLIP`); main+0x135f740's
head is a player taking the coin (never here). (4) A stuck query links no rider (`ITEM_STUCK_NOLINK`, solid.md "acc12").

**Not read / not handled**: +0x684 for the coin (taken -1 as items); the coin's hit callback main+0x136b9a0 (masks say it pairs only with carriers' sides, whose throw is the carrier's callback: not needed); a
coin beyond 15 in a trial (CH_GU_COINEV); a coin with no note-block rider bit left (5 + items + k > 31: CH_GU_RIDERBIT
when it lands on row 83).

## The feet link: who rides (2026-11-15, mach2; item.h `item_feet_link`, `Item.qy`, `Item.feet_link`)

A shape carries (main+0xe2c2f0 -> 0xe2c870) only the movers in its feet rider list and clears the list in the same
update; a mover's query links it (main+0xe20230, after the last casts of main+0xe19390) only when core+0x326 bit 1
(never here), or it moved in y since its last query by more than 1e-5 (core+0x2a0 -> the place this query ends at,
core+0x2a8 -> the place the last one ended at; a claw's second-half move does not count), or this query's vertical
push core+0x2b4 is beyond 1e-5. A walking or resting item or Bob-omb always has the push (its gravity step undone by the
floor); a **claw-released item in WaitInAir** (state 16, no move) resting on a top has neither and stops riding the
next update. Seen in runs/mach2a_trace (long item records): cls610 2000081941 spring 229 let go by claw 228 on carrier
260's top at 4,493: its ride +0x674 is -1.5 at 4,493 and 0 from 4,494 (core +0x2b4 0 at 4,493). Settles that input and
14a0401228 (spring 118 at 4,349, the same way). The spring's rider scan walks the same list (hit.md), so chamber.h's
`ch_spring_search` takes only linked riders. Bob-ombs: chamber.h keeps the link in `Trial.bob_link` / `bob_qy`. (Only
the feet: condition 4, the opposite record on the same shape, is not modelled.)

## A held item set down on a rising spring rides half the step (2026-11-15, mach2; SETTLED 2026-11-16, acc5)

**Settled (acc5): the spring's own preExecute halves a rising ride.** The spring's vtable +0x40 is not the enemy
base's main+0x128a2d0 but main+0x13b83f0 (read in the instructions; vtables from the dumps' +0x00: spring 0x293c1a0,
P-switch 0x29400f8 and carrier 0x2940b48 +0x40 = main+0x135a8f0 (only +0xd2a = 0, then main+0x128a2d0), coin
0x2930180 and Bob-omb 0x28baeb8 +0x40 = main+0x128a2d0, claw and note-block bounce main+0x8d7c70):

    s = +0x258; if (s > 0 && (byte +0x658 bit 2)) +0x258 = s + (s < 0 ? -s : s) * -0.5f;
    +0xd2a = 0; tail call main+0x128a2d0 (which copies +0x254/+0x258 to +0x674/+0x678, then main+0x8d7c70 adds them)

+0x658 bit 2 is the hold of a spring's rider search (+0x658 |= 7, chamber.h `ch_spring_search`), set by the lower
spring's update earlier in the same frame (the end-of-frame dump of the rider shows 0x103 before the first halved ride,
0x107 after it), and kept by the query while +0x524 bit 19 holds. So **every spring standing (or held by a claw) on a
rising spring's top gets half the top's step**; a falling top (s < 0), a P-switch rider (main+0x135a8f0) and a
Bob-omb get the full step. Surveyed with `simwork/acc5/ridechk2.py` over 20 mach3cls dumps: every "half" case is a
spring rider on a rising top, every spring rider on a falling top is "full". It shows in a trial only when the rider
does not fall onto the top anyway: a claw-held spring (no gravity in state 16) whose hand rose. item.h
`item_step_pre` (`ITEM_SPRING_HALF_RIDE`, default 1). Exact to 4,930 now: 0400510901, 0000400251, 0000023101,
0200050010, 0080110003, 0012800021, 2210118c40. Not in the inventory before (the function-entry profile starts
inside the update); added as ported.

Old notes:

cls610 0400510901 spring 108 (claw 228) pushed up onto spring 130's top at 3,009 while 130 rides P-switch 152 upward
3.825 a frame: the game's ride at 3,010 is +1.912476 (= half), at 3,011 +1.318726 (= half of 130's top step 2.637); the
model's (solid_ride from the hit point at 108's final y) gives the full step, so 108 ends 0.29 px high with no ground.
cls3d 0000400251 spring 229 on rising spring 126 at 3,899: the same (game +1.818726, half of 3.6375). With
main+0xe2c870's arithmetic (dy = top now - H.y) the game's recorded feet
hit point H lies halfway along the top's rise of the frame after the landing, not at the rider's final y. Where the
query puts H for a feet "pushed from inside" onto a moving top is solid.h's (chamber.md "Wanted from the parts").

## acc10 (2026-11-16): the hit from below (+0x2bc = 8, vtable +0x140)

The actor's frame calc main+0x8d7c70 (from the preExecute, after the carry and vtable +0x138) looks at the bump counter
+0x2bc: 8 -> 7 and vtable +0x140; 1 to 7 (or more than 8) only loses one a frame. A block's bump attack (main+0x138dc50) writes the
8. For springs, P-switches and carriers +0x140 is main+0x135a960 (read): unless +0x524 bit 15, +0x524 bits 19, 20 and
+0x658 bits 0..3, 6..8 cleared and **vy = 3**; with bit 15 only +0x658 bit 24 cleared. item.h `item_step_pre`. This is
also what gave the dropped items their 3.0 at 2,200 (item_drop_init). The bump attack here comes from a coin block broken
by an explosion after the flip (chamber.md "acc10", `ch_brk_touch`): 0c04100000 P-switch 152 falling through the broken
block at (3, 88) at 4,933 (+0x2bc 8), vy 3 - 0.1875 at 4,934; 000300d285 spring 229 the same one update later (vy 2.8125 at 4,935).
