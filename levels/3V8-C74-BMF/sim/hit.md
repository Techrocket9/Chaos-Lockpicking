# The hit phase (3V8-C74-BMF's chamber)

## acc17 (2026-11-26): the box test's first two comparisons are inclusive

main+0xe28e20 (decomp303/00e28e20.c l. 49-77) returns 0 only when b.x0 > a.x1 or b.x1 < a.x0 (and the same in y); then
the centre test `|d| < sum of half sizes` (strict). hit.h `hit_overlap` had strict edge tests (`HIT_EDGE_INCL` 1 now).
With edges exactly equal the centres, (x0 + x1) * 0.5 in float32, can still be closer than the half sizes: springs 229
and 114 exactly 16 apart at 2,427 of 3894f0001c@100 (114's right edge 124.334267 + 8 rounds down): +0x17a4 -+3.05e-6
in the dump (runs/acc17d11_trace).

Started 2026-11-14 late. `hit.h` decides which hit-phase event happens to whom; the effects are the parts' own
(bob.h, item.h, claw.h). [G] = the game's rule, [C] = this chamber; read / seen / checked as in the other notes.

## Where it stands

**The C check** (2026-11-15): `levels/3V8-C74-BMF/sim/hit_check.c` calls hit.h's functions on the dumps' final
positions of every update 2201..4930 and compares with the events the dumps show:

    cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/hit/hit_check levels/3V8-C74-BMF/sim/hit_check.c -lm
    extracted/levels/3V8-C74-BMF/simwork/hit/hit_check [-v N] 0000000000 0000000001 0000080000 1001000041 0000441002 0110820000

| Event (six reference trials) | observed | right | missed | false | detail wrong |
|---|---|---|---|---|---|
| carrier throws an item or a Bob-omb | 384 | 384 | 0 | 0 | 0 (direction) |
| carrier's list, ids and timers (carrier-updates with a list) | 13,102 | 13,100 | 2 | 0 | |
| P-switch bounces off a Bob-omb | 141 | 141 | 0 | 0 | 0 (variant) |
| spring-spring push (+0x17a4) | 214 | 214 | 0 | 0 | 0 (value, bit-exact) |
| Bob-omb touches Bob-omb (+0x528 bit 27) | 2584 | 2584 | 0 | 1 (was 4 before the pair order) | |
| spring's rider search (holds) | 243 | 243 | 0 | 0 | |
| claw's candidate line of sight (`simwork/hit/los.py`, Python) | 17 cases | 17 | 0 | 0 | |

Details of the check: the values "before the phase" of +0x2e4, +0xc38 and the enemy's +0x2e0 are the dump at t - 1
minus one; a Bob-omb thrown by a carrier in the same phase is tested at its place in the pair order (hit_pair_key;
the touch before the throw with the old facing): 1 false left of the 33 such cases (was 4); a rider
search hold is also counted when it is hidden in the dump by a throw in the same frame (the throw clears bit 19) or
followed by the spring's throw in the same update. The claw's line of sight is still checked by the Python script
on the 17 listed cases only (`hit_los_blocked` is not yet called inside claw_check).
The prototype `simwork/hit/proto.py` gave the same table (its one wrong throw direction was its own reading of the
state before the phase).

## The pass [G] (read: main+0xe28af0, 0xe28e20, 0xe2a1e0)

- **The grid's cell range, settled 2026-11-15 (mach2) from main+0xe2aa70**: `sub w9, w11, #1` (lo = c - 1, clamped at
  0) and `add w11, w11, #3` as the exclusive end (clamped to 0x2f / 0xef), both axes: cells cy - 1 .. cy + 2 and
  cx - 1 .. cx + 2, as below and as hit.h's `hit_pair_key` has it. (The range is
  not symmetric: one cell below the centre's, two above.)
- After both update passes, every registered collider is placed in a quadtree (6 levels; main+0xe29ad0 gives the
  cell of a box) and each collider tests the lists of the cells its box touches (main+0xe2a1e0) with main+0xe28af0.
  **The order of the pairs is not modelled** (it only matters when one actor gets two events in one frame).
- (Read 2026-11-15, main+0xe443c0 near 0xe45d80, 0xe2aa70, 0xe2a1e0; not yet modelled.) Every collider here has
  both halves <= 16, so none goes through the quadtree: they are taken in the order of the manager's collider list
  (manager+0x18); each one is first **tested against the colliders already placed** in a uniform grid (cell = its box
  centre clamped to the area and divided by the cell size at manager+0x4a8e4 / +0x4a8e8; the cells from one below to
  two above in each axis, rows outer, columns inner unless the flag at manager+0x4a8ec swaps them; within a cell in
  list order), with main+0xe28af0(this one, placed one), so **this one's callback runs first**; then it is placed in
  its own cell. Colliders with a half > 16 are walked through the quadtree (0xe2a1e0) after all the small ones. So
  the pair order follows the collider list's order (when colliders are added to it, the list insertion 0x262e00 and
  the cell size are not read yet) and the grid. Needed for: the 4 Bob-ombs thrown and touching (the touch callback
  sets +0x528 bit 27 and the throw's state change apparently clears it when the throw comes second), which Bob-omb
  bounces a P-switch when two meet it, the order of spring-spring additions.
- main+0xe28af0(A, B): not the same owner, neither disabled (+0xc8), same layer (+0xb0), **B.kind in A.mask and
  A.kind in B.mask** (+0x74, +0x80; a second kind / mask +0x78 / +0x88 only for kind 1), a per-kind counter
  (+0x19c + kind) below 10, the shape test (table main+0x28694b0 by shape type +0x70: box/box = main+0xe28e20). Then
  A's callback (+0x98)(A, B) unless B.flags (+0x90) bit 2, then B's callback (B, A) unless A.flags bit 2.
- main+0xe28e20 (box/box): boxes at +0x1b8 (min x, min y, max x, max y) = position + offset -+ half, float32; strict
  overlap of the boxes and |centre difference| < sum of halves on both axes; A's push = (sum - |d|) * 0.5 with the
  sign of A's centre minus B's, both axes; stored at A+0xd4 + 8 * B.kind, B gets the negation. `hit_overlap()`.

**acc12: the carrier's throw on equal centres.** main+0x13dbc40 throws to the left when the carrier's stored push for
the other's kind (+0xd4 + 8 * kind) is >= 0. main+0xe28e20 gives A (the later collider: 0xe28af0(s, p)) the push with
the sign of A's centre minus B's, 0 counting as +, and B the negation. So with equal centres the carrier, when it is the
earlier collider (always for a Bob-omb; always for a coin, list +0x28 tested after the main pass; for an item when the
carrier updated first), gets -sw/2 and throws to the right. `hit_carrier_throw(..., carrier_first)`, chamber.h
`CH_THROW_PAIR`. Settles the coins born at a carrier's x (242a844082, 1222443088, 1004150253, 020a212830, 1408c80c40,
2120100097, 2003400000).

## The order of the pairs [G] (read 2026-11-16: main+0xe443c0 lines ~770..1360 and ~2760..2810 of its decompile,
## 0xe2aa70, 0xe29dd0, 0xe2a020, 0xe29f40, 0x262e00, 0x136baf0, 0x136bc50, 0x128af18, 0x1292f28; heap dump checked)

`hit_pair_key()` in hit.h. (acc7: chamber.h's Bob-omb-against-Bob-omb block now runs in this order too, s's callback then
p's; the same-place rule's timer depends on it: chamber.md "acc7 round".) The manager (no-blocks trial at 2,400: 0x72db4c6808) has four active lists, each a sead
offset list whose node is in the collider at +0x20 (next at node+8): +0x10 (first at +0x18), +0x28, +0x40, +0x58, and
a pending list at +0x70 (node offset at +0x84, count +0x80).

- **Register** (0xe2a020): nothing if the collider is in an active list already; else appended to the pending list
  (0x262e00 appends at the tail). **Unregister** (0xe29f40): taken out of whichever active list holds it (0x136baf0
  also takes it out of the pending list).
- **Every enemy-based actor unregisters its colliders at the start of its update** (0x128acc0 at 0x128af18: the hit
  component's vtable +0 = 0x136baf0 for an item or carrier) **and registers them again after its collision query**
  (0x1290e30 at 0x1292f28: vtable +8 = 0x136bc50; collider +0x18 of the component, then +0x480, then the claw sensor
  when its conditions hold). So each frame they are re-appended in update order.
- **At the start of the hit phase** every pending collider is moved, in pending order, to the tail of an active list
  (0xe29dd0): kind 20 (claw) or mask 0x100000 (the claw sensors) -> +0x40; kind 1 -> +0x58; flags +0x90 bit 3 -> +0x28;
  else +0x10. A collider never unregistered keeps its place (the Bob-ombs' +0xd68, kind 18, meets nothing here).
  Heap dump, list +0x10 after update 2,400 of 0000000000: Bob-omb +0xd68 x 5 (225..221), then 251, 260, 229, (an
  actor of 0x72cb942a00, kind 3: not a chamber actor), 238, 258 (each actor's two colliders), then Bob-omb +0x1748
  225, 224, 223, 222, 221, then the player's three: exactly the frame's update order (items and carriers by y).
- **Cell size** (0xe443c0 near line 1150): 2 x the largest integer half of any registered collider (start 8),
  clamped to 16..32, per axis: 32 x 32 here (the sensors' halves are 16; dump: manager+0x4a8e4/8 = 32, 32). The flag
  +0x4a8ec (= the area's byte 3 != 0) is 1 here: it only swaps the cells' memory layout and picks the clamps x 0..767,
  y 0..2687 (main+0x2319818 / 0x2319c78 by the flag).
- **The main pass over list +0x10** (0xe45d70..): each collider in list order; if both halves <= 16, 0xe2aa70(c, 1):
  cell (cx, cy) = (u32)(clamp(centre) / 32); for rows cy - 1 .. cy + 2 (outer, clamped at 0) and columns cx - 1 ..
  cx + 2 (inner), each cell's colliders in the order they were placed, 0xe28af0(c, placed) (c's callback first); then
  c is appended to its own cell. A collider with a half > 16 (the explosion box, 18) is placed in the quadtree instead
  (0xe2a1e0(c, 1)). Every small one is also kept in an array (+0x1098) and, after the list, tests the quadtree
  (0xe2a1e0(c, 0): c's callback first). Then list +0x28 (tests only), list +0x58 (the player) and list +0x40: its
  colliders are split by mask bit 20 (byte +0x82 bit 4: the sensors, array +0x30a8) or not (the claws, array
  +0x50c0), and each claw is tested against every sensor in list order (the claw's callback first).
- Colliders registered during the phase (by callbacks) go through the pending list again at its end and only test.
- So for two small colliders at list places p < s: the call is 0xe28af0(s, p), in the order of (s, the rank of p's
  cell in s's scan, p). For the chamber: items and carriers by the frame's y order, then Bob-ombs 225 .. 221; a carrier
  is always earlier than a Bob-omb, so a Bob-omb's callback with a carrier runs before the carrier's throw.

Checked: the Bob-omb thrown and touching another in one phase. With the touch taken at its place in this order, and
tested with the facing before the throw when it comes first (the throw does not clear +0x528 bit 27: no code clears
it but the update's own clear, main+0x128a2d0), the 4 false touches go to 1 (0000000000 at 3,736, Bob-omb 223 against 224: a touch
before its throw from state 0 by this order and geometry; the game has none: open).

Consequences, in chamber.h's ch_hit_decide (2026-11-16):
- Bob-omb thrown and touching (above): the facing the touch is tested with is the throw's only if the carrier's pair
  comes first by `hit_pair_key`.
- Two springs: each spring's +0x17a4 is the float sum over its pairs **in pair order** (the later one's callback
  first: hit_spring_spring(later, earlier)); before, a spring with two partners kept the last pair's value only.
- A P-switch and several Bob-ombs: the item collider is always earlier in the list, so each Bob-omb's scan finds it,
  Bob-ombs in list order 225 .. 221, each bounce overwriting the last; the old rule "the first enemy in serial order
  bounces it" is the same thing (the last to apply is the lowest serial that passes). Kept, now explained.
- The claws against the sensors: list +0x40, each claw against every sensor in registration (= update) order; the
  candidate test replaces unless strictly nearer, so on an exact tie the later sensor in update order wins (not yet
  used by chamber.h, which walks items then Bob-ombs: the same order, since Bob-ombs update last; items among
  themselves by y order not by index: open, only exact ties).

## The P-switch's callback main+0x13ea980 (= 0x136b060) [G, read 2026-11-16; not all ported]

Owner must be of class 0x2869eb8 (an item). By the partner collider's second kind (+0x78; **0 for every chamber
collider but an explosion's, 6**: dumps 2026-11-15, so the branches below that test +0x78 = 3 never run here): 21 (a player's hip drop / spin, the segment tests 0xe2d2e0) and 28, 26, 11 (player attacks, the
P-switch's press machine +0x16c8 via 0x8b9320(…, 2 or 4)): none here. State 5 or 9: nothing. +0x525 bit 7: nothing.
Kind 10: a stomp-like bounce (vy 2.5 or 2, +0xd24 = 15): none here. Otherwise, unless the partner's +0xa0 kind is 20
or 21: main+0x135dc20 (two P-switches within 1 px, self on the ground under a ceiling with its box on: self is
deleted, +0x52 = 1, with the puff 0x135c4c0. **Met and ported 2026-11-23**: chamber.md "acc15" item 5, chamber.h
`ch_pswitch_dup`; it was "not met" in the small inputs of the first dumps), and if that did nothing, main+0x135d100 (the bounce off an enemy: hit_item_enemy) and
then the vtable +0x6a8 (not read). Partner kind 3 (any Bob-omb or sensor) sets +0xd29 = 0 in 0x135d100's tail. With a
spring partner (kind 19) the path is 0x135dc20 -> 0x135d100 (which needs an enemy: nothing) -> +0x6a8: **open**
(no event seen in the dumps).

Effect on the assembled trial (2026-11-16, first 5,000 inputs, same tree for the other parts): without these
changes 81.0%, with the pair order (Bob-omb touch facing, spring sums) 81.2%, with the read +0x530 bit 5 rule as
well (chamber.h `srode`: springs and P-switches with their box on) 82.3%. bench.sh at the end: 82.5% / 60.2% / 61.6%
(the other parts changed meanwhile too).

## The chamber's boxes [G per kind of actor] (seen in the long dumps: `simwork/item/cfield.py`)

| Actor | Collider | Offset / half | Kind | Mask | Callback |
|---|---|---|---|---|---|
| carrier 70 | +0x2c58 | (0, 8) / (8, 6) | 15 | 0x108342f | 0x136b990 (= 0x13dbc40: the springy side) |
| carrier 70 | +0x30c0 | same | 15 | 0x8000 | 0x136b080 (meets nothing here) |
| spring 48 | +0x2090 | (0, 6) / (8, 4) | 19 | 0x1000007 | 0x136b940 (meets nothing here) |
| spring 48 | +0x24f8 | (0, 6) / (8, 4) | 19 | 0x168900f | 0x136a850 |
| P-switch 49 | +0x2020 | (0, 9) / (16, 6) | 19 | 0x1000007 | 0x136b960 (meets nothing here) |
| P-switch 49 | +0x2488 | (0, 8) / (8, 7) | 19 | 0x1e8900f | 0x136b060 (= 0x13ea980) |
| Bob-omb 136 | +0xd68 | (0, 8) / (8, 8) | 18 | 0x848, flags 5 | 0x107ee90 (meets nothing here) |
| Bob-omb 136 | +0x1748 | (0, 8) / (8, 8) | 3 | 0x1c8d04f | 0x11ff860 |
| claw 28 | +0x3f0 | (0, -6) / (16, 10) | 20 | 0xd | 0x13e6fd0 (claw.md) |
| item / Bob-omb sensor | spring +0x26d0, P-switch +0x2660, Bob-omb +0x1bb0 | (0, 16) / (16, 16) | 3 | 0x100000 | 0x1207fc0 |

So the pairs that meet: carrier side with item / Bob-omb; item with item; item with Bob-omb; Bob-omb with Bob-omb;
claw with sensors. Registration: an item's colliders by main+0x136bc50 (item.md); the others are taken as always
registered (not read; no mismatch seen).

## The carrier's throw [G] (read: main+0x13dbc40, 0x128cae0; checked)

**(mach4, 2026-11-15)** Two more pieces, read (chamber.md "mach4 round"): (1) the list's callback main+0x13db390 runs for
every feet-cast hit on the carrier's top outside the first vertical pass, chosen or not (main+0xe2b3c0 -> main+0xe26fa0
-> the sweep's end, main+0xe24630): that is the kind of the 2 list misses below (chamber.h `CH_LIST_TOUCH`); (2) a
carrier's side shapes also throw from inside the thrown actor's query (wall callback main+0x137ffa0 -> main+0x13db8f0,
the same main+0x128cae0 test with the place being resolved): chamber.h `ch_side_launch`. Both need solid.h / bob.h
fields (chamber.md "Wanted (mach4)"). And the claws test the sensors in registration order (`CH_CLAW_ORDER`).

`hit_carrier_throw()`. For a carrier box / other box pair that overlaps: the carrier's x push px must not be within
1e-5 of 0; direction: px >= 0 (the carrier is to the right) -> thrown left (+0x658 0x40000; bob_ev_side_throw dir 1).
The other must have +0x2e4 == 0 (it is set to 2 by the throw), and main+0x128cae0 must say yes: state not 14, +0x524
bits 4 and 29 clear, +0x528 bit 20 clear, +0x520 bit 10 clear, +0x52c bit 30 clear; if +0xc38 > 0 (4 after a throw)
it is not thrown while it moves the way it would be thrown (x - +0x304). And it must not be in the carrier's list
(below). Then other+0x2e4 = 2, other+0x2e8 = the carrier's handle, the other's +0x1e0 (the throw itself; it applies
to an item already in state 12 too), and the carrier's own reaction (speed 0 unless its state is 1, 5, 8 or 14;
its machine at +0x1748 to state 2: carrier behaviour, claw.md's part).
The values of +0x2e4 / +0xc38 the test sees: the dump's value at t - 1 minus one (counted down in the update).
The one wrong direction: 0110820000 item 142 at 2555 (thrown R in the game, predicted L): not looked at.

**The carrier's list** (+0x16d0, 10 handles with timers at +0x1720) [G, read: main+0x13db390 (the carrier top shape's
owner callback) and the carrier's update main+0x13da5d0; checked: 13,100 of 13,102 carrier-updates with a list, ids
and timers exact]. `hit_slots_listed / touch / step / has`.
- **Only springs (profile 48) and carriers (70) go in it**, and only when their +0x2b8 != 1: the callback compares
  the other's profile id at +0x40 with 0x30 and 0x46. P-switches and Bob-ombs are never in it, so a Bob-omb standing
  on a carrier can be thrown the moment it touches the side (this was the 2,506 throw the assembly missed).
- The callback runs in the other's own collision when its feet meet the carrier's top: if the handle is in a slot,
  that slot's timer = 10; otherwise the first empty slot (lowest index) takes it with timer 10; all ten full: nothing.
- The carrier's update, after its base update (movement and collision, 0x128acc0), counts each timer down: a timer at
  0 or reaching 0 empties its slot. So a spring updating before the carrier in the frame shows 9 at the end of it, one
  after shows 10. The throw test asks only whether the handle is in a slot.
- hit_check: the two misses (0000080000 4,909 carrier 260 / spring 229; 0000441002 2,589 carrier 258 / spring 110) are
  springs separating from a carrier that sinks or that they leave upward: the game still touched (timer 10) though
  the spring's chosen feet record of that update no longer names the carrier (the callback must run for a contact
  that is not the chosen record). Not modelled.

## A P-switch bouncing off an enemy [G] (read: main+0x135d100, 0x135b980, 0x135ba30, 0x135c250; checked)

(mach3, 2026-11-15) The pairs go in the game's pair order (hit_pair_key, the Bob-omb the later collider at list place
104 - i); every passing pair calls main+0x135c250, so the item keeps the last pair's bounce (the lower serial of two
Bob-ombs) and each passing enemy gets its +0x2e0 in that order. chamber.h `CH_BOUNCE_ORDER`; chamber.md item 6.

`hit_item_enemy()` (item.md "Bouncing off an enemy" for the effect). Conditions, in order: the P-switch's box is off
(+0x6e8 object mode 1; **a spring's mode is always 0, so springs never bounce off an enemy**); item +0x524 bit 15 and
+0xd25 clear; the enemy "rising" (+0x524 & 0x6000 and vy < 0) needs enemy.y >= item.y and |dy| > 1, otherwise item.y
>= enemy.y and |dy| > 4 (the enemy's vtable +0x540 / +0x548, main+0x10780f0 / 0x1078100, return 0 for a Bob-omb);
item state not 5, 8, 10, 11, 13, 14; enemy +0x536 & 0x18 clear. Then with the item's push (px, py): |px| <= |py|
(side contact): |px| >= 0.5 and the enemy's +0x2e0 == 0 -> side variant (speed +-0.8 or 1.75 if rising, vy 0.8,
enemy +0x2e0 = 15); otherwise, unless py < 0 and |py| < 5: top variant (speed +-0.8, vy 1.75; enemy +0x2e0 = 25 if it
was 0). The enemy's +0x2e0 before the phase: dump at t - 1 minus one.
Observed-event detection: +0x688 == 30 at t without a new spring hold (+0x524 bit 19 newly set) — a bounce also
happens to a P-switch held by a spring.
**(acc8)** And to a P-switch held by a claw: chamber.h had skipped carried items (`!carried`, not from the code);
main+0x135d100's gates do not look at state 16, and a held P-switch's box is off unless it was on at the take (item.md).
0041121a81 P-switch 180, held by claw 228, gets the side variant's vy 0.8 at 3,120 (it does not move in state 16; the
enemy's +0x2e0 is set).

## Two springs [G] (read: main+0x136a850 near 0x136ac00; checked)

`hit_spring_spring()`. The spring's callback, for a partner collider of kind 19 owned by a spring (profile 0x30) not
in state 1, when both springs have +0x17ac set: adds to its own +0x17a4 its collider's push (stored at +0x16c =
+0xd4 + 8 * 19) times 0.4 (main+0x2319274), and to the partner's +0x17a4 the partner's push times 0.4. Both springs'
callbacks run, so each spring gets (0 + px * 0.4) + px * 0.4 for its own push px (the spring part consumes it in
its next update: item.md). +0x17ac is written at the end of the spring's update (main+0x13b8430, re-read 2026-11-15 mach3: 1
when +0x658 bit 0 is set, then 0 only if the chosen feet record is valid and its shape's owner is of class 0x2869eb8;
**no feet record is needed**: a spring held by another spring's rider search has +0x658 |= 7 in the air and pushes). A P-switch's collider does not push (its owner
is not profile 0x30); the P-switch's own callback with a spring was not read (no event seen).

## Bob-omb against Bob-omb [G] (read in part: main+0x11ff860 around 0x1201f08..0x1202820; checked)

`hit_bob_bob()`, called for each Bob-omb of a pair. The Bob-omb's callback, when its |vx| > 0.001 and +0x528 bit 27
is not already set (it never is before the phase: the update clears it), and the other is not among the things
riding it (its +0x6e8 list), and the vertical push is at least 4: with px its x push (from the pair), dcx = the
other's centre x minus its own, face +-1 (+0x26c): if |px| >= 0.1, |dcx| >= 0.01, px * face < 0 and dcx * face > 0,
+0x528 |= 0x8000000 (bob_ev_touch_enemy). The comparison of the code's other branch (box bottoms within 8, taken in a
mode not seen here) and the "same place, same direction" rule (bits 27 and 30, timer +0x2a8 = 8) were not met.
False: the 4 updates where the same Bob-omb is also thrown by a carrier in that phase show no bit 27 (its throw
probably runs first and the state change clears or blocks it; not read).
The Bob-omb's callback against an item or a carrier was not read beyond this (no other Bob-omb event was seen).

**(acc8, read in the instructions main+0x1202678..0x1202728)** The touch rule's dcx and the same-place rule's dcx, dcy
are taken from the owners' positions plus the colliders' offsets ((partner +0x230 + its collider +0x60) - (own +0x230 +
own +0x60), the same for y with +0x234 / +0x64), not from the boxes; the overlap test main+0xe28e20 does use the boxes'
middles ((x0 + x1) * 0.5). The two can differ in the last bit: 0800000000 at 3,861, Bob-ombs 221 at 59.41 and 222 at
59.4: position difference 0.0099983 (< 0.01: no touch), boxes' middles 0.010002 (the model touched, and 222 turned one
update early). `HitBox.cx`, `cy` (hit.h).

## The claw's candidate and its line of sight [G] (claw.md for the rest; checked on 17 cases)

claw.h decides the candidate except the course's segment test (main+0xe2d2e0 from the item's centre to the hand, mask
by direction). `hit_los_blocked()` with the carriers' faces (`hit_faces_carrier`): a face blocks when the segment
crosses it moving INTO it (left side x - 4 for a segment going right, right side x + 4 going left, top y + 16 going
down). All 14 frames where claw.h set a candidate and the game did not have the segment crossing carrier 258's left
face going right (0000000000/1/080000/441002 at 2823, 2824; 1001000041 at 2819, 3849..3851; 0000441002 at 3845, 3846);
the 3 candidates the game set with a carrier near (0000000001 2844, 1001000041 3861, 0000441002 4852) cross only the
carrier's bottom or nothing, which stops nothing. List and script: `simwork/hit/los_cases.txt`, `simwork/hit/los.py`.
Not done: the game's own ray code for the crossing (the float crossing here may differ on a grazing hit), P-switch
boxes and the springs' / P-switches' tops as faces (written in hit.h's comment, not met), tiles.

## A spring's rider search [G] (read: main+0x13b9a50; checked: `simwork/hit/riders.py <name>`)

`hit_spring_rider()`. In the spring's update (before its base update) it walks its top shape's list of things that
touched it: in practice the things whose chosen feet record (core+0x3c4 + 12 -> the record's owner, slot 2) named the
spring at their last collision, which for every rider is the previous update (a rider stands higher, so it updates
after the spring; Bob-ombs update last anyway). Added, and held, when vy <= 0 and not held already; for an enemy also
+0x520 bit 10 clear and (+0x524 & 0x10400010) == 0. Checked against the holds the dumps show (+0x524 bit 19 newly set;
or, for a spring whose launch flag is set, the throw in the same update): 243 of 244; the other is a spring 229 on
spring 238 at 2820 of 0000000001 that a carrier throws in the same frame (the throw clears +0x524 bits 19 and 20).
**Corrected 2026-11-15 (mach2, main+0x13b9a50 read again; chamber.h
`ch_spring_search`):** the rider's kind byte +0x2b8 is 3 for a Bob-omb and **5 for springs, P-switches, carriers and
coins** (dumps), so items take the enemy branch (EnemyUber class: main+0xd83ac0 (false here), rising with +0x684 == -1,
+0x521 bit 2, +0x524 & 0x10400010, +0x32c/+0x330); with +0x16d0 > 19 nothing at all; **a rider already listed goes on
to the hold only when its kind is 5** (`ldrb [+0x2b8]; cmp #5; b.eq` at main+0x13b9d7c; the reading below had it the
other way round); and the list is the top shape's feet rider list, whose members are the movers linked at their last
query (item.md "The feet link").
Read in full 2026-11-16 (main+0x13b9a50): for each record of the top shape's rider list (record+0x10 -> +0x188 =
the rider), only if the rider's collision object (+0x358) has a non-zero float at +8 (not modelled: what it is, all
riders seen pass); by the rider's type +0x2b8: 1 = player (its own branch, a bit in +0x16cd; none here); 0, 2, 4
(items): vy <= 0; 3, 5 (enemies): refused if the segment test main+0xd83ac0 from the rider's centre (+0x2f8/+0x2fc
offsets) to the spring's centre hits (not modelled), or (vy > 0 and +0x684 == -1), or +0x521 bit 2, or +0x524 &
0x10400010, or (+0x32c != 0 and byte +0x330 not 0 and not 0xff) (the last not modelled: 0 here). Then, if fewer than 20
in the list (+0x16e0, count +0x16d0): already listed -> a type 5 is skipped, others go on to the hold; else appended
(count capped at 20); the hold: unless vtable +0x1d0 (held already), vtable +0x1c0. hit.h takes +0x684 as -1 (every
dumped item and Bob-omb). Open: the collision object's +8 test, the segment test (enemies).

## Not done / gaps

- (Settled 2026-11-16: the pair order, "The order of the pairs" above; 1 thrown-and-touching case still false:
  0000000000 at 3,736, Bob-omb 223.)
- The check is a Python prototype over the dumps (`simwork/hit/proto.py`, `riders.py`, `los.py`), not yet a C
  checker calling hit.h; hit.h's functions are the same tests, transcribed (float32 in both).
- (2026-11-15, hit2) Read: main+0x11ff860's dispatch, case 6 and the damage path ("read to the end of case 6" below); the
  spring's callback main+0x136a850 to the end and the P-switch's vtable +0x6a8 (main+0x135bfd0): nothing more here
  ("Callbacks read to the end" below). Not read: the carrier's callback main+0x136b990 beyond the throw, the carrier
  in state 8, the player branches;
  0x13db390 inside the collision core (the 2 list misses).
- The values the tests read "before the phase" (+0x2e4, +0xc38, the enemy's +0x2e0) are taken as the dump at t - 1
  minus one (counted down in the update); where +0x2e0 is counted down was not read.
- The one wrong throw direction (0110820000 item 142 at 2555).

## Wants

- solid.h: nothing needed; a segment query over the same faces as the sensors (for the claw's line of sight) would
  replace `hit_los_blocked`'s float crossing with the game's ray code.

## An exploding Bob-omb (2026-11-15) [G, seen; chamber.md "Decisions"]

`hit_box_blast()`, `hit_bob_blast()`. A Bob-omb that died (squashed: the death function main+0x128e8f0, state 4)
keeps its +0x1748 collider for 16 hit phases (D .. D + 15; "The lifetime" below) at its death place with half 18 x 18 (offset (0, 8)) and mask 0x10200cf (read 2026-11-16: main+0x1208390's branch for +0x52c bit 1, set by the explosion's start main+0x1081e20 with +0x53c = 16; the mask is main+0x28fefb8)
(kinds 0, 1, 2, 3, 6, 7, 17, 24: here only Bob-ombs, kind 3). A living Bob-omb it overlaps in a hit phase is
knocked out (state 4, +0x520 bit 10, vy 3.9, its collider disabled; no death call, not counted, no explosion of its
own). Every knock-out in 31 game inputs with an early death fits the box (up to |dx| 25.4, |dy| 24.9) and none
outside it. The callback (0x11ff860 with the explosion's mask) was not read.

## A Bob-omb thrown and touching in one phase

chamber.h tests the touch of a Bob-omb the carrier throws in the same phase with the facing the throw gave it. That
matches 29 of the 33 cases. In the other 4 the game shows no bit 27 although the geometry is the same, which fits the
throw coming second and clearing the bit (bob_change_state). That is the pair order (see "The pass").

## The claw's line of sight sees P-switch boxes (2026-11-16)

chamber.h passes `hit_los_blocked` the registered P-switch boxes as four faces (left x - 8 for a sight line going
right, right x + 8 going left, bottom y going up, top y + 16 going down) besides the carriers' faces, never the
candidate's own. Seen: 0110820000 at 3,450, claw 228 and P-switch 156 flying under P-switch 164 (box registered): the
line from 156's centre to the hand crosses 164's box bottom and the game sets no candidate. The items' tops (one-way,
going down) were tried as well and changed nothing in 5,000 trials.

## Where the 2026-11-16 session stopped (written 2026-11-15 after the limit)

Done: the pair order (above), +0x530 bit 5 (item.md, claw.md), the P-switch press settled as impossible here
(item.md "The P-switch press"), the blast box's shape from main+0x1208390. Not done: the Bob-omb callback 0x11ff860
beyond the touch branch, the carrier's and spring's callbacks beyond throw / push, the P-switch's vtable +0x6a8,
0x1209ba0's readers, the 0010000202 box-after-launch timing, the classification. (Two helper readers were cut off by
the usage limit; nothing of theirs is used.)

## The Bob-omb's callback main+0x11ff860 and the explosion: read to the end of case 6 (2026-11-15, hit2)

**The dispatch** (lines 70..190 of `extracted/decomp303/011ff860.c`; param_1 = this Bob-omb's collider +0x1748,
param_2 = the partner's; lVar28 = the hit component, embedded at actor+0x1730 for a Bob-omb):
- Nothing if the owner has +0x521 bit 2 (dead: +0x520 bit 10) or +0x52a bit 4, unless +0x52c has both 0x60000000;
  nothing while the component's +0x468 bit 1. **In either case the collider disables itself (+0xc8 = 1) for the rest
  of the phase** (LAB_012040b4; main+0xe443c0 clears +0xc8 and the per-kind counters +0x19c.. of every collider at
  the start of each phase).
- Partner flag +0x91 bit 6 (players): per-player timers +0x208 / +0x218 (index = partner owner +0x288). Partner
  +0x91 bit 1 with an owner of type 3/4 of class 0x285c958 whose list +0x1840 names this one: return (not here).
- Then by the partner's **second kind +0x78** (its kind 2 replaced by +0xa0 when this collider's +0x94 bit 0):
  2 -> main+0x129b140; 20..23 -> component +0x298 > 0 returns, else 0x129b140; 24 -> +0x238 (per player) / 0x129b2e0;
  25 -> +0x228 / 0x129b140; 28 -> +0x268 (per player); default: kind 12 colliders against 20/21 use +0x298, others
  with second kind 3, 4, 5, 8 go to 0x129b140; **6 (an explosion)**, below. Before the switch: this +0x90 bit 12
  with the partner's bit 12 (or this bit 32): return.
- **case 6** (lines 193..292): (a) this owner +0xcfd bit 1 and the partner's +0x91 bit 7: return. (b) Only when the
  partner's owner is an enemy (class 0x2852768): both kind 3 and both owners +0x521 bit 5: if |this push x (+0xec)|
  < 0.001 and this collider's own second kind is 6 (an explosion meeting an explosion), +0x90 bit 8 clear, both +0x88
  bit 6, partner +0x91 bit 0 clear and the two owners' x steps (+0x230 - +0x304) within [main+0x2318704, 0.001]:
  return ("moving together"). (c) (version > 0) both kind 3, **the partner's +0x91 bit 1 clear, its owner's +0x524
  bit 4 clear** and (its +0x52f bit 1 or +0x520 & 0x1806000): a state-9 owner with +0x404 < 5 (and two flag
  conditions) returns; then if this owner is an enemy without +0x524 bit 4, not in state 14, and |push x * push y| <
  main+0x2318d00: the segment from the partner's centre to this one's, main+0xd83ac0 then main+0xd83c70 (with the two
  owners): a hit returns. (d) a global +0xe8 with the partner's +0x52e bit 0 and this +0x91 bit 0: per-player timer
  +0x278. Then on to the common part.
- **The common part** (LAB_011ffabc): own +0x32c equal to the partner's (non-zero), own +0x548 == the partner's
  handle (+0x30) unless the partner's second kind is 2, the partner's handle in the component's list (+0x2b0 count,
  +0x2b8), the game style 3 / +0x4e1 bit 5 / both +0x535 bit 7, own handle in the partner's component list: each
  returns. (All zero / empty for the Bob-ombs in the dumps: +0x548, component +0x2b0, +0x468, +0x32c.) Then kind-0
  partners (players) and +0x535 bits 6 / 7 paths (not here), and at LAB_01200804 the **damage path**: if the
  partner's second kind is not 0, main+0x12053f0 gives a damage number; -1 goes to the non-damage path (LAB_01200d90:
  the Bob-omb-against-Bob-omb touch rules, main+0x1205200 for a second kind 6 with +0x91 bit 4 clear), anything else
  goes to main+0x123a500 (the reaction; 9 = refused -> the non-damage path).
- main+0x12053f0 for second kind 6: -1 if this collider's +0x88 lacks bit 6 (a Bob-omb's is 0xffffddff), or this
  owner is an enemy for which main+0x12a55d0 holds and the partner's +0x93 bit 0 is set (the explosion's +0x93 is 0);
  else **6** (0x29 if the partner's owner has +0x52c bit 31; not here). (Style-4 team checks: not here.)
- main+0x123a500(component +0x6b8, 6, ...): the reaction from the enemy's damage table (+0x3f0, row 6 at +0x800;
  +0x536 bit 3 or the table's +0xc00 change it for profiles 0x32/0x33 only), main+0x128f790, the state's +0x78 when
  +0x6a8 has bit 6 (0 here), then 0x123aca0 / 0x123b1c0 apply it. The result for a Bob-omb in state 0 or 12 is the
  knock-out (state 4, +0x520 bit 10 (0x418), vy 3.9; the dumps); 0x128f790 and the table were not read, so whether a
  state refuses it (state 2 on the parachute, 16 held by a claw) is not known: every knock-out in the dumps came from
  state 0 or 12. Afterwards the owner has +0x521 bit 2, so the tail disables this collider.

**The explosion's own collider** (dumps: 0004000001 at 2,586, 0006b10804 at 4,892): kind 3, second kind 6, mask
0x10200cf, second mask 0x8000000, **flags 0x211** (+0x91 bit 1 set), **callback main+0x1206370**, which acts only on a
partner of kind 1 (second kind 0x1b) or kind 0 / 2 (players): nothing for Bob-ombs. The owner has +0x524 bit 4 (set
by the state-4 enter main+0x1081e20).

**So the knock-out rule is the model's** (`hit_bob_blast`: every living Bob-omb whose box overlaps): the clear-line
test of case 6 (c) never runs for a Bob-omb's explosion (the partner's +0x91 bit 1 and its owner's +0x524 bit 4 are
both set), the moving-together exception needs this collider to be an explosion too, and nothing disables the
explosion's collider during the phase (its callback does nothing to Bob-ombs; 0004000001 at 2,586: its +0xc8 stays
0, its kind-3 counter is 2, and 222 and 223 are both knocked out). The earlier note that the line test spares a
Bob-omb was wrong.

**The lifetime, from the code** (corrected 2026-11-15, mach2): main+0x1081e20 sets +0x53c = 16 in the death update D
(inside the collision of 0x128acc0). State 4's update is main+0x1082350 (table main+0x28ba558: enter 0x1081e20,
update 0x1082350, exit 0x1082370): when +0x53c == 0 it sets +0x31c = 1 and the delete request +0x52 = 1. **main+0x128acc0
counts +0x53c down and then calls the state's execute** (`*(*(actor+0x6b0))`, decompile l. 79-110), so the state's update
reads 15 at D + 1, ..., 0 at D + 16 and asks for the delete in update D + 16. main+0xe28af0 refuses any pair whose owner
has +0x52 set. Phases D .. D + 15: **16** (the earlier reading had the execute before the countdown and said 17).
Dumps: +0x52 = 1 in the record where +0x53c reads 0, D + 16, for 221 of 2028400828, 222 of 002a01110f, 221 of
0200100408; in 0200100408 at 3,360 (D + 16) Bob-omb 225 is inside 221's box (dx 25.5) and is not knocked out.

**The two overnight candidates** (game dumps `runs/collsq_trace/`, 0x3000-byte records, made by the collision
worker; `chamber_check -root simwork/hit2/rootcs`):
- **002a01110f**: Bob-omb 222 is squashed at 3,948 (record 3,949). Its explosion takes the coin at tile (9, 96)
  (crush.md's reach), and **the game makes a loose coin actor, profile 75 (serial 506), at (9.5, 96)**, which falls
  (vy -6.34), lands on spring 229 (rising after a launch) at 4,042 and is in its rider list from 4,043 (+0x16d0 = 1,
  handle ...1fa). Bob-omb 225, held by claw 237, lands on 229 at 4,043 and is held at 4,044 (+0x16d0 = 2). The model
  has no coin actor: its spring 229 finds only 225 (at 4,044), so its press starts one update late (game press 1 at
  4,044, model at 4,045) and the claw-held 225 rides 1 px high from 4,044 (first difference: Bob-omb 225 and claw 237
  at 4,044; the item one-ulp ride at 2,955 heals the next update). Then the model kills all five at the switch, the
  game one (+ the earlier one). Not the explosion's knock-out.
- **2028400828**: Bob-omb 221 squashed at 3,330 (record 3,331); a profile-75 coin (serial 434) appears at (5.5, 90)
  and is gone after 2 updates. First difference: **claw 237 at 3,131** (before the death): its hand x 251.037 in the
  game, 250.217 in the model, holding spring 118 with Bob-omb 222 riding it and Bob-omb 223 rising under it (223's
  head at the spring); the next update both are at 249.352 again, but 222's ride carries the 0.82 px. The held spring's
  own update in the game ended 0.82 px right of the model's (its last displacement +0x560 = +0.336 against a hand
  step of -0.77). Not found yet (claw / item / solid: what moves a held spring right while a Bob-omb's head is under
  it).
- Every profile-75 coin: chamber.h now **refuses** a trial in which an explosion before the switch takes a coin
  (`CH_GU_COIN`, 128; `-DCH_COIN_GIVEUP=0` turns it off), since the coin actor is not modelled.


## Callbacks read to the end (2026-11-15, hit2)

**Second kinds.** Every chamber collider has second kind +0x78 = 0 and +0xa0 = 0 (dumps of 2028400828, all Bob-ombs,
springs, P-switches, carriers), except an exploding Bob-omb's (6). So every branch that tests a partner's +0x78 or
+0xa0 for 3, 10, 11, 20, 21, 26, 28 is dead here.

**The spring's callback main+0x136a850, to the end.** Partner kind 0x15 (a player's hip drop): its own long branch
(not here). Then the spring-spring push (`hit_spring_spring`, partner kind 19 of profile 0x30, both +0x17ac). Then at
0x136ac28, for a partner second kind other than 3, 20, 21: second kind 10 (stomp-like: vy 2.5 or 2, +0xd24 = 15):
never; otherwise, unless the partner's +0xa0 is 3, 20 or 21: if vtable +0x5f0 and the +0x6e8 object's mode (+0x148)
is 1: main+0x135d100 (the bounce off an enemy) and vtable +0x6a8 — a spring's mode is always 0 (hit.md "A P-switch
bouncing"), so nothing. The tail (the item knocked up: vy 2.5, +0xd25 = 15 or 25, machine reset) needs a partner of
second kind / +0xa0 3, 20 or 21: never here. **So the spring's callback does only the push in this chamber.**

**The P-switch's vtable +0x6a8 = main+0x135bfd0** (vtables main+0x29400f8 / 0x2942a60). Returns at once with +0x523
bit 1, +0x525 bit 7, state 7, the +0x6e8 object's vtable +0x20 true, or vtable +0x5f0 (main+0x135b640) false. A
partner of kind 19 (spring or P-switch) goes on only when both owners are in state 15 and move the same way (+0x274
product > 0): never here; kind 3 or 5: main+0x12042f0, which is false unless the game style is 4 (3D World): never
here. Then (never) +0x6c8 += the push. **Nothing in this chamber**, with a spring partner or a Bob-omb.

**main+0x1209ba0** (the hit component's timers): read in full; every int timer +0x1f8..+0x2a8 counted down when not
zero, called at the start of the actor's update from the unregister (main+0x1207fd0 Bob-omb, 0x136baf0 item). The
readers in main+0x11ff860: +0x1f8..+0x294 are per player index (the partner owner's +0x288 < 4: never here); +0x298
(second kinds 20..23, kind-12 colliders: never); +0x2a0 (kind-0 partners: players); **+0x2a8 the same-place touch
timer** (set to 8 by the same-place rule; chamber.h `bob_t2a8`, counted down at the start of `ch_bob_update`: the
right place).

**The touch rule's vertical test** (main+0x11ff860 l. 1202..1326, braces read again): nothing unless |vx| > 0.001.
Then the decompile's `if (style == 4) { team test; rider lists; vertical push >= 4 } else { box bottoms }`: in the
3D World style only, the team test, the two rider lists (+0x6e8 -> +0x300) and |push y| >= 4; **in every other style
(this course) |own bottom - other bottom| < 8** (own +0x52c bit 7 would compare the tops: never here), then the push
rule and the same-place rule. hit.h's `hit_bob_bob` now takes the bottoms (`HIT_TOUCH_PUSHY=1`: the old |py| >= 4,
which differs only at |dy| == 8 exactly); the rider lists are not tested here (chamber.md's earlier note had them).
(A first reading took the else for the |vx| <= 0.001 case and let standing Bob-ombs touch: 16.4% / 1.6% / 13.4%,
dropped.)

**The false touch, 0000000000 at 3,736, Bob-omb 223 against 224** (thrown by a carrier in the same phase): by the
geometry and the rule as read every condition holds (223 vx -0.4864, facing left, 224 3.05 px left, py 8), and the
game has no bit 27 at the end of 3,736 although only main+0x128b250 after the update clears it. Still open; the
conditions not checked are the two rider lists (+0x6e8 objects: neither stands on the other) and the +0x52b bit 3
gate (bit 27 left from 3,735's phase: cleared by 0x128b250 after 3,736's update? if 0x128b250 runs only in some
states this would explain it: not read).

**The coordinator's (3) and (4)** (2026-11-15): chamber.h's claw candidates now use solid.h's `solid_los_blocked` (the
game's segment code over the static shapes and the frame's registered actor shapes from `ch_shapes`, the candidate's
own excluded; `CH_LOS_SOLID`, default 1; 0 = the older hit.h faces). hit_check's claw candidates are not checked in C
(still `simwork/hit/los.py`). The carrier list's two misses: solid.md's owner-callback rule (only feet contacts call
the owner callback) does not by itself explain them (the misses are springs whose chosen feet record of that update no
longer names the carrier); not settled.

**The carrier's callback main+0x136b990** (= thunk of main+0x13dbc40), its dispatch read 2026-11-15: a partner of
second kind 20, 21 or 3 (or +0xa0 3, 20, 21) takes the "knock" tail (as the spring's: vy 2.5, +0xd25; never here, all
second kinds are 0); second kind 10: main+0x135cd20 (never); then by the partner's kind: 0 / 2 (players: their own
path, per-player timer +0x1f8, main+0x160ba50), and kinds 3, 5, 6, 7, 10, 12, 14, 15, 19 the throw (`hit_carrier_throw`,
read and checked before). So in this chamber the carrier's callback is the throw only.
