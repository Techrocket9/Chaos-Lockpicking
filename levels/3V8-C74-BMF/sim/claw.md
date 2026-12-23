# Claws (profile 28, SwingCrane) and carriers (profile 70, JumpStepSide)

## acc17 (2026-11-26): a coin squashed in the hand; the claws are compared now

A loose coin that is squashed (or crushed at the flip) while a claw holds it stays a state-4 actor for one more update
(+0x52 set on that update), as a dead Bob-omb or a crushed item does: the claw's second half follows it on the death
frame, and the next update's step 3 lets go because its state is not 0x10, with the cooldown (+0x608 = 30 -> 29).
chamber.h `CH_COIN_DEAD`, `CH_COIN_HELD_CRUSH`. Dumped: runs/acc17d8_trace (1dda208000@3, claw 228 at 3,122 / 3,123).
The compare tool of acc17 (`simwork/acc17/tools/jt.c`) checks both claws' hands against the live log every update: on
2,367 game-checked candidate trials and 837 fresh ones the hands are exact wherever the items are.

**The take tests the candidate's state again** [G] (`CLAW_TAKE_STATE`, claw.h `claw_update`): main+0x13e87c0 (decomp303
013e87c0.c l. 67-70) calls the component's vtable +0 (main+0x10be860) before it takes, and that goes through vtable
+0x68 = main+0x10bf3c0, whose l. 23-28 return 0 for state (+0x400) 4 or 0x10; on a refusal +0x5f8 = 0 (l. 170), no
cooldown. The model applied the state part in the hit phase only, so a Bob-omb knocked out by a blast in the very hit
phase that made it the candidate (state 4 from then on) was taken on the next update and let go one update later with
the cooldown 30. Seen in the held-out set, from the live log (no dump): 1b0fd00042@100, Bob-omb 222 knocked out at
3,861 while claw 237's candidate; the game's hand swings on at 3,862 (88.3176, 1395.2513). Exact to the end with it.

State on 2026-11-14, afternoon. `claw.h` (model), `claw_tables.h` (made by `claw_tables_gen.py`), `claw_check.c`
(checker) are next to this file and build.

**Where it stands** (`claw_check`, built with `-O2 -ffp-contract=off`; the six files of `runs/ref_trace/` and
three longer dumps of mine in `runs/claww_trace/`, each to update 4,930; every file gives the same counts):

| What | One-step | Free-running |
|---|---|---|
| Carriers 258, 260: position and last displacement | 2,620 + 2,616 of 2,620 + 2,616 updates | the same: whole trials exact |
| Claws 228, 237: anchor, hand, velocity, angular velocity, direction, rope ends, link length, taut, hold, handle, cooldown (23 fields) | 2,664 + 2,652 of 2,664 + 2,652 updates | the same: whole trials exact (6 of 6 reference files, 9 of 9 with mine) |
| Which thing becomes a claw's candidate (the hit phase), per claw-frame without a held thing | 21,967 of 21,981 in the six reference files; all 46 candidates the game set are predicted, with the right item | not run free |
| An item's "last claw" (my long dumps only, where the component is in the record) | 121,208 of 121,208 item-frames | carried by the model throughout |

In the free-running claw check the other actors come from the dump, and so does the candidate. The 14 frames
where the hit-phase model sets a candidate and the game does not are all decided by the one test `claw.h` takes
as an input: the course's segment test between the item and the hand (a carrier was in the way in all 14).

Each rule is marked **[game]** (true of the game's claws, tracks, carry components anywhere) or **[course]**
(this chamber only), and *checked* (bit-exact against the dumps) or *read* (from the code only).
Scratch: `extracted/levels/3V8-C74-BMF/simwork/claw/` (disassemblies `dis_*.txt`; dump readers `ev.py` (a claw
and one item side by side), `links.py` (the update list from a dump), `comp2.py` (an item's carry component over
time), `cand2.py` (candidate prediction), `coll.py` (colliders in a record); the built `claw_check`).
Decompiles: `extracted/decomp303/` (project `extracted/ghidra_quick303_claw`). Addresses are main+ (v3.0.3).
Positions in px, y up. My own dumps: `runs/claww_trace/` (1001000041, 3ffff80000, two no-blocks: records of
0x9800 bytes for profiles 136, 28, 48, 49, 70) and `runs/clawx_trace/` (carriers, 0xa000 bytes, updates
2300..3000).

## Update order inside one frame [game] (a section of its own: it applies to every actor)

**The update list** (*read* in 0xd5eef0 -> 0xd5f140; *checked*: the list's links are in every dumped actor at
+0x128 (previous) / +0x130 (next), `simwork/claw/links.py` prints the chain):

- A new actor is put **before the first actor whose profile id is the same or higher**. So the list is in
  **ascending profile id, and within one profile the newest actor (highest serial) comes first**. (Several
  actors of one profile made in the same frame: each goes before the one made just before it, same result.)
- Seen in the dump of 1001000041 on update 2400: `237 228 | (note-block bounces 36, newest first) | x | 238 229
  120 108 | 251 172 148 | x | 260 258 | x | 225 224 223 222 221 | ...` (x = an actor that is not dumped), i.e.
  claws 28, bounces 36, springs 48, P-switches 49, carriers 70, Bob-ombs 136.
- The `.live` and `.mem` files are in another order (the list at +0x118 of the same object, link at actor+0x148,
  creation order). That is not the update order.

**Two passes, then the hit boxes** (*read* in 0xe443c0 -> 0xd64080 -> 0xd5f1f0):

1. Pass 1: for each actor in order, vtable +0x40, then +0x48 (the update). An actor whose +0x48 returns 1 goes
   on a second list; one that returns something else gets +0x58(2) at once and no +0x50.
2. Pass 2: for each actor of the second list, in the same order, +0x50 and then +0x58(2).
3. After both passes the area update recomputes every hit box from the actors' positions (centre = position +
   offset, +- half size) and tests pairs (0xe28af0); the callbacks run there. So a hit callback sees the
   positions **as the frame leaves them**, and what it sets is first read by the next frame's updates.

- The claw's +0x48 (0x13e7b10) always returns 1, so its +0x50 (0x13e7f30) runs in pass 2, after every actor's
  +0x48.
- The enemy base (Bob-omb, spring, P-switch, carrier) +0x48 is 0x128acc0: state, then normally the movement and
  collision 0x1290e30 itself, and it returns 0. (It returns 1 and leaves 0x1290e30, which is also its +0x50, to
  pass 2 only when `+0x32c != 0 && ...`, `+0x52c & 0x500000`, state 0xd or `+0x537 bit 4`; not seen for a held
  thing.)
- **So for a claw and anything it can hold** (*checked*: every take, carried update and let-go of the nine files
  is bit-exact with this order, and takes are not with the other):
  1. pass 1, first: the claws' updates, 237 then 228. A claw reads the other actors **as the previous frame left
     them** and writes the held thing's position;
  2. pass 1, later: springs, P-switches, carriers, Bob-ombs update, the held thing from where the claw put it;
  3. pass 2: the claws' second halves, 237 then 228: the hand is moved to where the held thing now is;
  4. hit boxes: a claw that holds nothing may get a candidate for the next frame.

**The sorted mode** (*read*; whether it is on in these trials is not known). The list object has a byte at
+0x138. With it set, 0xd5f1f0 rebuilds an ordered list at the start of every frame by walking the list above: an
actor with **profile id 48..74 and byte +0x53 == 0** has the key `y` (vtable +0x118 returns +0x234, as the
previous frame left it) and is inserted before the first keyed entry whose key is strictly greater (else
appended); every other actor is appended; profiles 83 (player), 127 and 252 are set aside and placed by another
rule (not read). Since the keyed profiles are contiguous in the list, the effect is: **springs 48, P-switches
49, the Muncher 67 and carriers 70 update in ascending y** (equal y: the list's order), everything else as
above. The byte is set for the lists named "Main" and "Sub" where a course's lists are made (0x16af670,
0x16af720) and not for the lists named "Default" (0x17068f0, 0x1788960). The chamber is the sub-area, so it is
probably set here, but nothing of the claws can tell (claws are never keyed and always come first). A test for
the item part: two keyed actors whose interaction depends on which went first. If title-screen play used a
"Default" list and real course play the sorted one, the two would differ for springs, P-switches and carriers.

Nothing in the chamber draws random numbers (coordinator: 900 extra steps of the generator left the no-blocks
trial byte-identical).

## The track follower [game], and this chamber's track [course]

*Checked: every update of both carriers and both anchors in all nine files.*

- [game] The follower's straight-piece state (0xd5fc80; speed at follower+0xc0): each update
  `d = target - pos; len = sqrtf(dx*dx + dy*dy); if (len > 0) d *= 1/len; pos += d * speed`, then, if
  `|target.x - pos.x| <= speed * 0.7f` the x is set to the target's, likewise y, and when both were set the
  follower is at the node and takes the next target. So the step into a node is longer than the speed.
  A claw's rider (0x13d73c0) sets the speed every update: 0.75, or 1.5 when its last argument is 1 (the claw
  passes 0); the carriers run at 1.5. The follower runs on the middle line of the track tiles and the rider is
  `follower - offset` (offset (0, 8) for a claw); `claw.h` works in the rider's coordinates.
- [game] Not modelled: curved pieces (follower+0x8c == 2), the turn-round branch (follower+0xa0), leaving the
  track (rider+0x120 == 0: free fall with -0.05 gravity to -4, removed 48 px below the area), track ends.
- [course] The track is one rectangle, corners (88,1344) (88,1472) (344,1472) (344,1344) in rider coordinates;
  the targets are the corners (no snap is seen between corners).
- [course] Carriers (serials 258, 260): clockwise (up the left side), made on 2310 at (88,1360) and on 2314 at
  (328,1344); lap 510 updates. Corner steps of the first lap: 258: (88,1469.5) on 2383 -> (88,1472) on 2384;
  (341.5,1472) on 2553 -> (344,1472); (344,1346) on 2638 -> (344,1344); (90.5,1344) on 2808 -> (88,1344);
  (88,1470) on 2893 -> (88,1472) on 2894. 260: (88,1344) on 2474; (88,1470) on 2558 -> (88,1472) on 2559.
- [course] Claw 228's anchor: made on 2266 at (136,1472), **counter-clockwise** (left along the top); corners on
  2330, 2500, 2841, 3011, 3352...; lap 1022. Claw 237's: made on 2278 at (344,1424), **clockwise** (down the
  right side); corners on 2384, 2725, 2895, 3236...; lap 1022.
- The anchor's path does not depend on what is carried (identical in all files): it is a function of the update
  number, and so is a carrier's position.

## Carriers (profile 70) [game unless said]

- Position +0x230/+0x234 from the follower above; +0x560/+0x564 is the last displacement, +0x404 a counter.
  A model needs only the update number.
- Hit boxes (colliders, *read from the dump*, `coll.py`): two boxes centre (x, y + 8), half size (8, 6), i.e.
  x - 8 .. x + 8, y + 2 .. y + 14: one of kind 15 with mask 0x108342f and callback 0x136b990 (actor+0x2c58), one
  of kind 15 with mask 0x8000 and callback 0x136b080 (actor+0x30c0). What the callbacks do (the throw by the
  springy side) is not read: it belongs to the things they throw.
- Its solid shape (what a thing stands on) is in the course-collision system, not in these boxes: not read.
- A carrier has a carry component (-22, -34 like a spring) and the big sensor box that claws use, but **the
  sensor is never registered** (its box stays at +-FLT_MAX in every dumped update), so a claw can never take a
  carrier. Why it is not registered is not read (a P-switch on a track has it registered).

## The claw: fields (offsets in the actor) [game]

| Offset | What |
|---|---|
| +0x230/+0x234 | the hand (the reported position); +0x304/+0x308 previous, +0x310/+0x314 copy |
| +0x23c/+0x240 | not the hand's velocity (stays 0 on a track) |
| +0x3f0 | the hand's collider: centre (x, y - 6), half size (16, 10), kind 20, mask 0xd, callback 0x13e6fd0; its box is at +0x5a8..+0x5b4 |
| +0x5b8 | pointer to the track rider (actor+0x1320; follower = rider+8) |
| +0x5c0 | pointer to the swing object = actor+0x690 |
| +0x5c8/+0x5cc | the anchor (written by the track rider each update) |
| +0x5d4 | u8 holding; +0x5d5 u8 "took it this update" (cleared in +0x50) |
| +0x5d8/+0x5dc | hand of the last update |
| +0x5e4/+0x5e5 | in-liquid flags (0 here) |
| +0x5f8 | u64 handle of the held actor, or of the candidate while not holding (low 32 bits = serial) |
| +0x608 | cooldown after letting go: set to 30, counts down; nothing can be taken while it is not 0 |
| +0x60c | another timer (player only) |
| +0x6a0/+0x6a4 | swing+0x10/+0x14: hand velocity vx, vy |
| +0x6a8 | swing+0x18: s32 angular velocity (2^32 = full turn) |
| +0x6ac | swing+0x1c: a float from the held thing (2.0 for a spring; only handed to the drawing) |
| +0x6b0/+0x6b4 | swing+0x20/+0x24: unit vector anchor -> hand used last update |
| +0x6c8 | swing+0x38: u8 "rope taut" from the last update |
| +0x6f6 | swing+0x66: u8 length limit on (1) |
| +0x6f8 | the rope object (vtable 0x29f8778): +0x768/+0x76c = rope+0x70/+0x74 end A, +0x770/+0x774 = rope+0x78/+0x7c end B, +0x7e4 = rope+0xec link length, +0x760 = rope+0x68 (1.0), +0x78c = rope+0x94 (1.0), +0x7d0 = rope+0xd8 (1) |

The rope has 6 nodes (vtable +0 returns 6), so 5 links; rope length `L = 5 * link` (link = rope+0xec, 7.0 at
rest, so L = 35). The links' own simulation (0x12ba300, node positions at +0xfa0...) is drawing only.

[course] In the frame a claw is made the game has already run one swing step: hand = anchor + (0.0031, -35),
v = (0.00414473, -0.187449) (bits 0x3b87d09a, 0xbe3ff2ac), w = 2833485, e = (0, -1), taut, link 7, holding its
spring (229 or 238). `claw_init` has these values (*checked* against both claws' first records).

## The claw's update, vtable +0x48 = 0x13e7b10 [game] (*checked* as a whole)

In this order (vtable +0x40 = 0x8d7c70 runs first: +0x304/+0x308 = +0x310/+0x314, the hand):

1. Liquid flags (+0x5e4, +0x5e5, +0x5e8, +0x5ec). All 0 here (*read*; the liquid branch of the swing step,
   half speed and -2 fall limit, is not in `claw.h`).
2. **Anchor**: the track rider moves it (above).
3. **Letting go** (only if holding): look the held actor up by handle. If it is gone: holding = 0, handle = 0.
   Otherwise with `d = |hand - anchor|` (old hand, the anchor just moved):
   - `d > 48` -> let go (*read*; not seen);
   - `d < 24` and bit 0 of +0x2b8 of the held thing's collision object (`*(item+0x650) + 0x10`) -> let go
     (*checked*: 9 let-goes; it happens when a carrier lifts the held thing towards the anchor). That bit
     equals bit 0 of item+0x658 on 99.8% of records but not always; the checker uses the real one when the
     record is long enough;
   - otherwise let go if the held thing's carry component says so (vtable +0x30 = 0x10bece0): **true if**
     `(item+0x658 & 0xc000c) != 0` or `item+0x52a bit 3` or `(item+0x52e & 0x50) != 0` or the item's state
     `item+0x400 != 0x10` (*checked*: the other 47 of the 56 let-goes in the six reference files); else, once the component's timer is 0 (comp+0x3c:
     110 at a take, -2 per frame while carried (the component's +0x10 runs twice a frame); 0 for the springs the
     claws start with), true if a player is at `|player.x - item.x| <= 35.2` and
     `-260 <= player.y - item.y <= 0` (*read*: Mario stands at (8, 1408) in every dumped update, so this needs
     a held thing at x <= 43.2; `claw.h` then sets CLAW_EV_REFUSE because the player's own flags in that test
     are not modelled).
   - Letting go: handle = 0, holding = 0, the component's +0x18 (0x10beb20) runs, **+0x608 = 30**. 0x10beb20:
     comp+0x10 = 0, comp+0x28 = 0 (not carried), comp+0x18 = this claw's handle ("last claw"), comp+0x2c/+0x30 =
     (hand.x, hand.y + comp+0x20); for an item still in state 0x10: z restored; if it touches nothing
     (the three flag tests above all 0), comp+0x40 |= 1 and it stays in state 0x10; if it touches something its
     state is changed (0, 1, 2, 6 or 0x11 by its flags). (*read*: this is the item's side.)
4. +0x608 and +0x60c count down (the 30 set in step 3 becomes 29 in the same update).
5. **Taking** (0x13e87c0; only if a candidate handle is in +0x5f8 and not holding): look it up; it must still
   pass "can it be taken" (below) and not be carried by another claw (comp+0x28 == 0). Then
   `iy = item.y - comp+0x20; fy = hand.y - (item.y - comp+0x24); d = |anchor - (item.x, iy)|`;
   if `fy < 10 && fy > -8 && d < 46`:
   - hand (+0x230, +0x304, +0x310 and y likewise) = (item.x, iy);
   - `link = (d2 >= 24) ? min(d2, 48) / 5 : 4.8f` with `d2 = |hand - anchor|` (the new hand);
   - `vx = clamp(R.x + item.vx + vx, -7, 7)`, `vy = vy + (R.y + item.vy)` with the item's velocity
     (+0x23c/+0x240) and R = (+0x310, +0x314) of the item's collision object (0 in every dumped record);
   - component +8 (0x10be9c0): item put at (hand.x, hand.y + comp+0x20), comp+0x10 = the claw, comp+0x28 = 1,
     comp+0x3c = 110, item z += 0.1, item state -> 0x10;
   - holding = 1, +0x5d5 = 1, +0x5d8.. = hand.
   Otherwise: handle = 0, holding = 0. (*checked*: all 46 takes in the six reference files and 10 more in 3ffff80000, of springs,
   P-switches and Bob-ombs; every candidate the game set was taken on the next update.)
6. **Swing step** 0x1ca03f0 (below).
7. 0x13e8bf0: only for a held player. Nothing for items.
8. +0x5d8.. = hand.
9. If holding: component +0x10 (0x10beb00): comp+0x3c counts down, **item.x = hand.x, item.y = hand.y +
   comp+0x20** (only +0x230/+0x234 are written).

**Carry component constants** (actor+0x390 -> an object far into the actor; *read from the long dumps*):
comp+0x20 / comp+0x24 = -22 / -34 for a spring, -22 / -34 for a P-switch, **-21 / -34 for a Bob-omb**, -22 / -34
for a carrier; comp+0x34 = 30 for all. They come from the actor's parameter file (0x1289424), so they are per
kind of actor [game]. A held spring hangs 22 px below the hand, a Bob-omb 21.

## The swing step 0x1ca03f0 [game] (*checked*: every update)

State: hand h, velocity v, s32 angular velocity w, last direction e, taut flag, rope ends A (rope+0x70) and B
(rope+0x78) **as left by the previous frame**, link. All float32, no fused multiply-adds:

```
dy = A.y - B.y; dx = A.x - B.x; len = sqrtf(dx*dx + dy*dy)
inv = 1 / len; if (len > 0) { dx = dx*inv; dy = dy*inv }
r = len / (1.0f * (1.0f * (link * 5.0f)));  r = (r < 0) ? 0 : min(r, 1)
if (taut) { s = sqrtf(vx*vx + vy*vy);
  if (s > 0) { k = 1/s; c = (k*vx)*(-dx) - (k*vy)*dy;
    if (c < 0) { t = (s*c) * 0.3f; a = (t < 0) ? -t : t;  vx = a*(-dx) + vx; vy = a*(-dy) + vy } } }
vy = vy + -0.1875f; if (vy < -4) vy = -4
if (r <= 0.98f || (e.x == 0 && e.y == 0)) dw = 0
else { dw = (s32)((float)(atan2i(dy, dx) - atan2i(e.y, e.x)) * 0.05f); w += dw }     (atan2i = 0xd5db50)
if (!(dx * e.x > 0)) { if (|w| < 0x2d82d8) w = (w >= 0) ? 0x2d82d8 : -0x2d82d8 }
w = (s32)((float)w * 0.95f); clamp to [-0x38e38e3, 0x38e38e3]
if (w != 0) { (sn, cs) = sead table sine and cosine of the u32 angle w
  vx = r * ((dx*cs - sn*dy) - dx) + vx;  vy = r * ((dx*sn + dy*cs) - dy) + vy
  if (r > 0.98f) { q = (r * sine(dw)) * 0.1f; vx = vx + dx*q; vy = vy + dy*q } }
vx = clamp(vx, -7, 7); vy = clamp(vy, -7, 7)
e = (dx, dy);  h.x = h.x + vx; h.y = vy + h.y
A = (h.x, h.y + -2); B = (anchor.x, anchor.y + 2)      (the anchor already moved this update)
d2 = A - B; len2 = sqrtf(...); normalise as above
ex = len2 - ((link*5) + 4);  taut = ex > 0;  if (taut) { h.x = h.x - d2.x*ex; h.y = h.y - d2.y*ex }
A = (h.x, h.y + -1); B = (anchor.x, anchor.y + 2)
```

The tables (sine/cosine 0x23385b8, arctangent 0x23395c8 through 0x27eed0) are sead's; `claw_tables_gen.py`
computes them from their definitions and they equal the game image bit for bit. The exact operand order of every
line is in `claw.h` (`claw_swing_step`).

## The claw's second half, vtable +0x50 = 0x13e7f30, run in pass 2 [game] (*checked*: every update)

1. If holding and the held actor exists: `n = (item.x, item.y - comp+0x20)`; `o = (+0x304, +0x308)` (the hand
   before this frame's swing step); `m = hand - o` (what the swing step did). The hand (+0x230, +0x304, +0x310)
   is set to n: **the hand follows the held thing**, which its own update may have moved (pushed out of the
   floor, lifted by a carrier). Unless the thing was taken this update (+0x5d5):
   - if the component's +0x48 (0x10bf1b0: the item moved in x this frame (item.x - item+0x304) and has bit 5
     (moving right) or bit 4 (left) of +0x659) -> `vx *= -0.3f; vy *= -0.0f`;
   - if component +0x38 (item+0x658 bit 0) or +0x40 (item+0x65b bit 0) -> `vx = 0`;
   - `ratio = (|m| > 1e-5) ? |n - o| / |m| : 0`, clamped to [0, 1]; `vx *= ratio; vy *= ratio`.
2. **Link length**: `d = |hand - anchor|; link = (d >= 24) ? min(d, 48) / 5 : 4.8f;`
   `t = link - 7; step = (t < 0.05f) ? 0.0475f : min(t, 1) * 0.95f;` then link moves toward 7 by step without
   passing it (below 7: `link + step`, 7 if that is >= 7; above: `link - step`, 7 if that is <= 7).
3. `A = (hand.x, hand.y + -1); B = (anchor.x, anchor.y + 2)`; the links are simulated (drawing).
4. +0x5d8.. = hand; +0x5d5 = 0; if holding, component +0x10 again (item = hand + (0, comp+0x20), timer - 1).

## Becoming a candidate: the hit callback 0x13e6fd0 [game] (*checked* except the segment test; `claw_hit_test`)

It runs in the hit-box phase at the end of a frame (after both passes), for each pair (the claw's collider, an
item's **sensor**) whose boxes overlap:

- The claw's collider: centre (hand.x, hand.y - 6), half size (16, 10). An item's sensor: centre (x, y + 16),
  half size (16, 16), kind 3, mask 0x100000 (spring actor+0x26d0, P-switch +0x2660, Bob-omb +0x1bb0; the other
  colliders of an item do not pair with the claw's: 0xe28af0 needs each one's kind in the other's mask).
  Boxes are made from the positions the frame ended with: `c = pos + offset; min = c - half; max = c + half`.
  Overlap (0xe28e20): `minB <= maxA && minA <= maxB` on both axes and
  `|(minA+maxA)*0.5 - (minB+maxB)*0.5| < halfA + halfB` on both axes.
- The sensor is registered only while the item can be taken at all: in the dumps it is registered in every
  record except state 0x10 (held), state 4, the frame the actor is made, and the single frame in which a held
  thing has been knocked into another state but the claw has not let go yet (the checker uses: not held by a
  claw, state not 4 or 0x10, not its first frame). A carrier's never is.
- The callback: nothing if the claw is holding. The item must pass "can it be taken". Then
  `fy = hand.y - (item.y - comp+0x24)`, `d = |anchor - (item.x, item.y - comp+0x20)|` must have
  `fy < 10 && fy > -8 && d < 46`. If there is a candidate already: the new one replaces it unless the old one is
  strictly nearer to the hand (`|hand - old.pos| < |hand - new.pos|` keeps the old). Then `+0x5f8 = item handle`,
  swing+0x1c = component +0x50().
- **Can it be taken** (the component's vtable +0 = 0x10be860):
  - the claw's +0x608 must be 0;
  - if the item has `(+0x52f & 6) != 0` or `+0x523 bit 0`, its "last claw" (comp+0x18) is forgotten first;
  - 0x10bf3c0: the item needs `+0x530 bit 5 == 0` (read 2026-11-16: the enemy base update main+0x128acc0 copies it at
    its start from its +0x6e8 object's flags +0x120 bit 7, which main+0x107cbc0 sets when an enemy-class rider on one of
    the item's shapes has an object of mode 0, main+0x1380320: a spring, or a P-switch with its box on; Bob-ombs have
    no such object; chamber.h `srode`), `+0x537 bit 6 == 0`, (`+0x32c == 0` or byte +0x330 == 0xff),
    state (+0x400) not 4 and not 0x10; **the claw must not be the item's last claw**; and the straight line from
    the item's centre (item.pos + (+0x2f8, +0x2fc) = (x, y + 8) for all three kinds) to the hand must not be
    blocked: 0xd84ff0 -> the course segment test 0xe2d2e0(query, 0, from = centre, to = hand, mask, 1, 1) with
    the item itself on the query's ignore list (query: flags word 0x1000000, the list at +0x20 with one entry)
    and `mask = (hand.x > c.x ? 1 : 0) | (hand.x < c.x ? 2 : 0) | (hand.y > c.y ? 4 : 0) | (hand.y < c.y ? 8 : 0)`
    (`claw_los_mask`). **This test is an input to `claw.h`.** It sees other actors' solid shapes, not only
    tiles: in all 14 frames where everything else held and the game set no candidate, carrier 258's body
    (taken as x - 8 .. x + 8, y .. y + 16) is on the segment (through its left side in the three worked by
    hand); 4 candidates the game did set also have such a box on the segment (from below, in the one worked by
    hand), so the box alone does not decide it. `claw_check -v`
    lists both sets (centre, hand) as test cases for whoever models 0xe2d2e0 with the carriers in it;
  - the item's current state object must answer true at its vtable +0xf0: it does (a constant 1) for every
    state of a spring, P-switch, Bob-omb and carrier except state 5 (a test, not read).
- **The last claw is also forgotten by distance** (0xd85220, called from the enemy's +0x58 = 0x128b250 every
  frame right after the item's update): when `|centre - (claw.hand.x, claw.hand.y - 6)| > comp+0x34 (= 30)`,
  with the hand that claw has at that moment (after its pass-1 update). `claw_item_forget`. *Checked*: the
  model's last claw equals comp+0x18 on all 121,208 item-frames of the long dumps.
- The order in which the pairs are tested (hit.md "The order of the pairs", ported mach4 as chamber.h `CH_CLAW_ORDER`):
  the sensors in registration order = the frame's update order (items by y order, then Bob-ombs 225 .. 221); on an
  exact tie the later one wins (0028380901 at 2,845: three Bob-ombs at one place, the claw takes 221).
- **A loose coin (profile 75) is a candidate too** (six of the 47 classified mismatches, chamber.md "mach4 round"):
  **modelled (acc11, `CH_COIN_CLAW`)**: tested after the items and before the Bob-ombs, newest coin first; the items'
  sensor conditions and "can it be taken"; held 22 below the hand; comp+0x24 / +0x34 taken as the items' (-34 / 30,
  not read for the coin); the coin's own side in item.h / chamber.h (`ch_coin_take`, `ch_coin_let_go`).
  **(acc15, 2026-11-23)** The coin forgets its last claw by distance too (its vtable +0x58 is the enemy's
  main+0x128b250 -> 0xd85220): chamber.h `CH_COIN_FORGET`; until then a coin was never taken twice by one claw.

## What the other parts must supply

- **Order**: claws before everything they touch (see "Update order"): all values a claw's update reads are the
  previous frame's; all values its second half reads are this frame's, after the item's update.
- From a held item, read by the claw's update (previous frame's values): `+0x658 & 0xc000c`, `+0x52a bit 3`,
  `+0x52e & 0x50`, state `+0x400`, bit 0 of +0x2b8 of its collision object, its position (for the player test).
- From a held item, read by the claw's second half (this frame's values): position, `+0x304` (its x before its
  move), `+0x659` bits 4 and 5, `+0x658` bit 0, `+0x65b` bit 0.
- From a candidate at the take (previous frame's values): position, velocity (+0x23c/+0x240), +0x310/+0x314 of
  its collision object, comp+0x28, and "can it be taken".
- For the hit phase (the frame's final values): position, state, the flags under "can it be taken", the last
  claw, whether the sensor is registered; and from the course the segment test.
- **The item's side of being held** (ClawItem events in `claw.h`): at a take the item's state becomes 0x10 and
  z += 0.1; every claw update and again in pass 2 the claw writes item.x/item.y = hand + (0, comp+0x20) (the
  item's own update runs in between, from that place, and may move it); on letting go the item gets the state
  change described in step 3 and remembers the claw as its last claw.
- A thing knocked out of the hand (a held spring thrown by a carrier's side goes to state 0xc with +0x658 =
  0x40000 at the end of that frame): the claw lets go on its next update because the state is no longer 0x10.

## A held Bob-omb that dies (2026-11-15, mach2; chamber.h ch_find / ch_view)

A Bob-omb squashed while a claw holds it (death in its own update, state 4) still exists for its explosion's 16 hit
phases, so in that frame the claw's second half follows it (hand = its place - comp+0x20, the swing's ratio etc. from
a state-4 actor whose +0x658 the state change main+0x1296da0 has masked to & 0x580000000), and on the next update the
claw lets go of it by its state (not 0x10) with the cooldown +0x608 = 30. The model had dropped the dead one, so the
hand stayed at its first-half place and the claw "lost" its item without the cooldown (0200100408, claw 237 holding
Bob-omb 221 squashed at 3,344: game hand 298.470 = 221's x, +0x608 = 29 at 3,345; now exact to the end). A knocked-out
held Bob-omb is the same (state 4, let go on the next update). The explosion box sits at the actor's place after the
second half.

## Open

- The course's segment test for "can it be taken" (0xe2d2e0 with the carriers' solid shapes): an input here.
- The order in which the hit phase tests pairs (only for exact ties in distance).
- The carrier's solid shape and what its two callbacks do; why its sensor is never registered.
- Sorted mode on or off in these trials (see "Update order").
- Not seen, so only read: let-go by `d > 48`; the player-below rule (CLAW_EV_REFUSE); liquids; state 5 of an
  item; a thing carried by one claw being the candidate of the other (comp+0x28 stops the take); R != 0 at a
  take; a held thing that is gone.
- `claw_init` / `carrier_init` take their values from the dumps of the frames the actors are made in (identical
  in all files); how the game arrives at them (the claw's init 0x13e7780 runs one swing step) is not modelled.
  Read in part 2026-11-16 (main+0x13e7780): it draws a counter (an area-wide (n + 1) % 100) into +0x238 (z), makes the
  swing object (0x68 bytes, 0x1c9ff60) with an initial velocity from main+0x23391b8..0x23391c4 times main+0x231880c,
  makes the track rider when +0x59 bit 2 (anchor = follower - offset), **registers its hand collider +0x3f0 once
  (0xe2a020)**, so the claws' colliders keep their place at the head of list +0x40 and the sensors (re-registered
  every frame) follow them (hit.md "The order of the pairs"). The values claw_init copies are not yet derived from it.
