# The course-collision query of an enemy or item (main+0x12941e0 -> 0x1079e20 -> 0xe19390)

## acc17 (2026-11-26): visiting order for every cast, the opposite direction's slot, the note-block ground bit

Details, dumps and numbers: chamber.md "acc17". What changed in solid.h, each behind its flag:

- `SOLID_BOX_RANK`: a box's cell-list key is its own owner's rank (`SolidBox.upd`), not the rank found through the
  owner's top (a P-switch with its box on lists no top). `solid_box_rank`.
- `SOLID_CAST_ORDER`: the head cast and the side casts take the hitting boxes (and, in a side cast, the carriers' sides)
  in the visiting order the feet cast already used: first searched cell holding the shape, then the cell list
  (`solid_hit_order`). In a side cast boxes and carrier sides are one sequence with main+0xe212b0 in full
  (`solid_side_prefer`: farther from E replaces; within the tolerance the higher priority, box 9 over carrier side 4,
  or the owner of last update's record). `solid_side_one` takes `top`, `ntop` (the carriers' ranks).
- `SOLID_PREV_RANK`: owners not yet updated in this frame are keyed by LAST frame's rank (`SolidTop.pupd`,
  `SolidBox.pupd`, set by whoever builds the lists; = `upd` when not known). `solid_reg_key2`.
- `SOLID_TIE_EXACT` is 0 now: the game's tolerance (the list order it needed is the above).
- `SOLID_OPP_PASS` (feet / head only): the end of main+0xe1cd80 with main+0xe214e0: each of two opposite directions takes
  its record from the slots at or above the other's chosen slot. The casts are split into scan (`solid_feet_scan`,
  `solid_head_cast` with a `SolidSlotSet`) and take (`solid_feet_take`, `solid_head_from_set`); `solid_vert_cast` runs
  `solid_opp_pass` between them, with the head's records of the same query only (`SOLID_OPP_STALE` 0: at a query's
  first feet cast the head has none; with 1 the last update's come through `SolidTiles.opp`, which the held-out set
  showed wrong). **Not ported for right / left.** `SolidRec` is 24 bytes.
- `SOLID_OSTK_238`: the owners' stuck words have a bit for serial 238 (`solid_ostk_bit`).
- `SOLID_GNOTE` (`SolidHit.gnote`: the chosen feet record's kind is 0x1b), `SOLID_NBOX_TOUCH` (`SolidHit.nbtouch`: the note
  blocks' own boxes the last feet cast hit, chosen or not), `SOLID_GROW_TILE` (`ground_row` is the tile's own row when the
  chosen record is on a tile's box but not on its top face).

## solid4 round (2026-11-16, night): the stuck test (core+0x2bc bit 8, +0x658 bit 38)

Scratch `extracted/levels/3V8-C74-BMF/simwork/solid4/` (`snap` = b4f5ef2's sim folder, `snap2` = 61bcbb3's (the speed
round 5 commit, which says its results equal b4f5ef2's; snap2 itself was not benched here: the rows below compare
w1 with snap's lines), `w1` = snap2 + this; `bench.sh`, `tests.sh`,
`cmp.sh`, `core.py <mem> <serial> <t0> <t1> off...` (core words per update), `scan38.py <mem>...` (the first update
each item or Bob-omb has +0x658 bit 38), dumps `runs/solid4a_trace` (2200104003, 3258..3265, cores),
`solid4b_trace` (0468000001, 0000e90881, 0x1800), `solid4c_trace` (0000e90881 2819..2827, cores), `solid4d_trace`
(0468000001, the coins)).

**What 2200104003 136 @3,263 was.** At 3,262 the game set core+0x2bc bit 8 (seen as +0x658 bit 38, written by
main+0x1079e20 from core+0x2bc bit 8) and kept the spring where it was; at 3,263 the query started from +0x304/+0x308
(core+0x2c4 = the last query's +0x2bc, bit 8 = core+0x2c5 bit 0: main+0xe19390 l. 86-90 puts +0x230/+0x234 back to
+0x304/+0x308 before anything else), so its feet were cast from exactly 1,360 = the bottom of P-switch 154's box,
inside it, and the pushed-through record moved it up 8. The model had applied gravity (1,359.8125, below the box).
`scan38.py` over mach3cls finds the same bit at the first difference of 0003004009 (114 @3,885), 011222800e (238
@4,560), 0a40000011 (238 @2,643), 21125028c0 (134 @4,601), 0080110003 (110 @3,016).

**The rule, read in the machine code** (main+0xe19390 0xe1b020..0xe1b4ac and 0xe1be24..0xe1bf64; Ghidra prints it at
l. 1137-1570 with the side-step smoothing of core+0x310/+0x314 wound through it; every path of that smoothing comes
back to 0xe1b048 / 0xe1b0c0 / 0xe1b044). After the final vertical pass and main+0xe1fc00 for both sides, with w8 =
core+0x2b8:
- guard: head = (w8 & 0x404000) (bit 14: chosen head record with +3, main+0xe19390 l. 1099; bit 22: the squeeze)
  or (bit 13 and the head mask word's bit 11, +0x3b5 bit 3); feet = bit 1 (chosen feet record with +3, l. 1019) or
  (bit 0 and +0x3c1 bit 3); right blocked = bit 26 (main+0xe1fc00: the chosen right record has +3) or (bit 24 and
  +0x39d bit 3); left = bit 27 or (bit 25 and +0x3a9 bit 3). The four mask words +0x39c + 0xc d are 0 for every chamber
  actor (dumped: springs, P-switches, Bob-ombs, coins), so: head record or squeeze, feet record, right and left records.
- actor byte +0x2b8 == 1: a horizontal segment query at mid height (main+0xe2d2e0, mask 3, with the core) decides.
  Items and coins have 5, Bob-ombs 3: **the other path** (0xe1b188):
- s = core+0x328 if bit 22 else the head's chosen slot (core+0x3cc). (a) s equals the right, left and feet chosen
  slots (core+0x3c4, +0x3c8, +0x3d0; a direction without a record has 0): stuck. (b) else bit 22: not. (c) else the
  head record H and the feet record F both exist, the owner of each (record +0x20, a handle) is a live actor and its
  shape is set, and H's shape contains F's place (record +0x14/+0x18) or F's shape contains H's place: the shape's
  vtable +0x50, main+0xe312c0 for a box (each face a half-plane, inclusive: L <= x <= R, B <= y <= T for the P-switch
  boxes) and main+0xdd0fc0 (returns 0) for a polyline. So only a P-switch box (or an owned static box: the row-125
  blocks, out of reach) can make (c) true.
- Then (0xe1be28..0xe1bf64) for each of the four chosen records whose shape has an owner with a core: that core's
  +0x2bc bit 8 clear, else not stuck. **Not modelled** (taken as clear): needs the owners' bit on SolidBox / SolidTop.
- Stuck: core+0x2bc |= 0x100 and the place goes back to core+0x2a8 (the place before: px, py).

`solid_stuck()` (solid.h, `SOLID_STUCK` default 1) after the final pass: SolidHit gets `stuck` and the final pass's
chosen records (`vf`, `vfslot`, `vyf`, `vh`, `vhb`, `vhsl`, `vhbest`); h.x, h.y = px, py when stuck. Every record of
the chamber's sensors has +3 ((+0x398 & 0x100) == 0). A trailing-sensor contact counts as the side's record (slot 2
for a box). The coin's query runs 1 px high, so `SolidSensors.place_dy` (new, -1 for the coin, 0 otherwise) brings the
places back to the actor's. The caller keeps the bit in +0x658 bit 38 and starts its next query from (px, py): bob.h
`bob_collide` (mine); item.h `item_collide` / `item_coin_collide` and chamber.h `ch_bob_update` (Wanted below). The
feet link (main+0xe20230, `item_feet_link`) compares the final place with the place the query started from: after a
stuck query that is (px, py), not the moved place (0000e90881 spring 229 at 2,823/2,824: stuck at 2,822, 2,824, 2,825,
2,826 in the game, not at 2,823; with the moved place the model linked it at 2,823, rode P-switch 174 at 2,824 and
missed the stuck at 2,824).

| Tree (private copies, `simwork/solid4/`) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap = b4f5ef2 (= snap2 = 61bcbb3 per the speed commit) | 4730 (94.6%) | 2765 (92.2%) | 914 (91.4%) |
| w1 first form (no place_dy, feet link from the moved place) | 4730 (94.6%) | 2781 (92.7%) | 934 (93.4%) |
| **w1 = snap2 + this + the Wanted edits** | **4730 (94.6%)** | **2781 (92.7%)** | **934 (93.4%)** |

w1 against snap: 3+ 17 better, 1 worse; 6-10 21 better, 1 worse; first 5,000 identical. Plain = zero-init on both
sets. The two worse ones were exact by luck: **0468000001** (3+): the model's coins are already wrong in snap2 (a coin
the game removes after 2 updates lives 59 in the model, wedged between P-switches 160 and 162, and the other coin is
0.03 px off from its 38th update; `runs/solid4d_trace`, the coin is not this part's), and with the stuck test that
wedged coin is now put back each update, which moves Bob-omb 223's note-block launch (3,566). **2440891000** (6-10):
snap leaves the game at 2,855 (spring 229, stuck in the game: +0x658 bit 38), w1 is exact to 3,058 (claw 228's hand,
then Bob-omb 221). Checkers (`tests.sh`): every line identical to snap2's, plain and zero-init (the reference dumps
have no stuck update). chamber_batch built with `-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1` from w1: per-trial lines identical to the plain build on all three sets (`hot.sh`).

Exact to 4,930 now (chamber_check on `runs/mach3cls_trace`): 2200104003, 0003004009, 011222800e, 34a0420220 (kind 1 of
the hand-over list) and 0a40000011 (kind 3); 0000e90881 too. Still open from kind 1: 0003007a85 112 @4,869 (y 0.06),
0020100441 229 @3,507 (y 4 px), 21125028c0 180 @4,568 (y 1,548.06 / 1,548), 24408b1000 (no dump). The `SOLID_HDEC_RESOLVE`
condition (main+0xe1de50 l. 261): read again, the code is "equal slots, the head record's owner handle alive, its
shape's +0x278 object's core +0x2ba bit 7"; the model's form is that; what made 0003021201 worse was not found here.

**Installed in the working tree:** solid.h (with `SOLID_STUCK` **0**: item.h does not carry the bit yet, and an end
revert without the start revert and the feet-link change is worse than none) and bob.h (carries the bit; inert while
SOLID_STUCK is 0). With SOLID_STUCK 0 the tree behaves as 61bcbb3.

**Wanted from the parts (solid4; exact text in `simwork/solid4/wanted_solid4_item.diff`,
`wanted_solid4_chamber.diff`, against 61bcbb3; then `SOLID_STUCK` 1 in solid.h):**
- item.h `item_sensors`: `s->place_dy = 0.0f;` `item_coin_sensors`: `s->place_dy = -1.0f;`. `item_collide` and
  `item_coin_collide`: `int stl = (int)((it->f658 >> 38) & 1u);` before `it->f660 = it->f658`; the query from
  `stl ? px : it->x, stl ? py : it->y` (the coin's `+ 1.0f` as now); after it `if (h.stuck) it->f658 |= 1ull << 38;`;
  `item_feet_link(..., stl ? py : it->y)`.
- chamber.h `ch_bob_update`: `ey = py` and `qx = px` when the Bob-omb's +0x658 bit 38 is set (its query starts from
  +0x304/+0x308).
- Not wanted yet, but open: the owners' stuck bit (0xe1be28..: each chosen record's owner's core+0x2bc bit 8 refuses
  the stuck); it needs a field on SolidBox / SolidTop (the item's +0x658 bit 38 this frame) from chamber.h.

**Kind 2 (the half ride): SETTLED 2026-11-16 (acc5), not this part's.** The spring's own preExecute (vtable +0x40 =
main+0x13b83f0) halves a positive +0x258 while +0x658 bit 2 is set (item.md "A held item set down on a rising
spring"); the record and main+0xe2c870 were right. Notes from before: `runs/solid4e_trace` (0400510901, 3,005..3,013, cores, claws). Spring 108 (held
by claw 228) lands on spring 130's top at 3,009 with its feet record's hit point ON the top (1,416.362 = 130's top
then); at 3,010 its query starts (core+0x308) at 1,418.5656 and is pushed to 130's top 1,420.187; the model starts at
1,420.48 (no hit). 1,420.48 - 1,418.5656 = 1.9125 = half of 130's step 3.825. So the recorded H is not halfway: what
differs is the place the held item's update starts from (the claw's put plus the ride). Either the claw's pass-1 hand
(its swing velocity after pass 2's `ratio` at 3,009) or the ride of a held item; not settled. claw_check on this
dump at 3,010 is the next step (it is the claw part's code).

## acc12 (2026-11-16, night): a stuck query joins no rider list

main+0xe19390's last step (the joins: main+0xe20230 for each side's chosen record and the relink into the shape's rider
list, and the handle words core+0x330..) runs only while core+0x2bd bit 0 is clear, and that is the stuck bit the step
before has just set. So a stuck mover is in no shape's list: no ride at
the next frame and no spring finds it. item.h `ITEM_STUCK_NOLINK` (Item.feet_link, chamber.h bob_link). Settles
0b14006224 (Bob-omb 224 at 3,250 squeezed on rising spring 238: the model's spring took and launched it each frame).

## solid3 round (2026-11-15, night): the thrown Bob-omb pushed out of a carrier's side (kind 1 of mach4)

Scratch `extracted/levels/3V8-C74-BMF/simwork/solid3/` (`snap` = 171b73b's sim folder + bob_sintab.h; `w1`..`w5`
cumulative copies; `bench.sh`, `tests.sh`, `queue.sh`, `cmp.sh` (per-trial better / worse), `classify.sh`, `peek.py`
(x, y, v, +0x304, +0x658 per update from a `.mem`), `near.py` (actors near a point from a `.live`)).

1. **The side margin compares the sensor's move from the ray's start S, 0.02 back step included** (w1; read
   main+0xe2b3c0 l. 213-327 and main+0xe1cd80 l. 125-135: S = core+0x2a8 + sensor offset - dir * 0.02 (main+0x231bea0 (1,
   0) / (-1, 0), main+0x2318e74 = 0.02), passed as param 3; case 0: `face now - face before < (E - f26) - (S - f26)`
   gives `S -= margin`, case 1 the mirror). solid_side_ray had taken the move without the 0.02 ("a sensor that did not
   move gets no margin", a fit to two item cases from before item_collide dropped the carrier sides for items). With a
   sensor moving with the face (both -1.5) the code's move is -1.48 > -1.5: the margin applies, S is 4 px further out,
   the "S behind the old face" test passes and the sensor is pushed out (+0x658 0x42000 when thrown). The rest of the
   margin condition, as read: margin > 0; the sensor's mask word bit 30 clear (and bit 31 only refuses springs' '$'
   shapes); the segment's angle the direction's (main+0x232d4b0); right: (last query's chosen right record on this shape,
   or core+0x2c0 bit 24 clear: the right sensor recorded nothing last query) and core+0x2b8 / +0x2c0 bit 31 clear; left:
   bit 25, bit 30. `margin_ok` (bob.h's `side_last`: the side's id, -2 another shape, -1 nothing) is that, less the
   bits 30 / 31 (never seen set). main+0xe21f70 is called with param 4 = 1 but acts only for dirs 2 and 3, so no
   stale-shape drop for sides. Settles 24c4700045 (the false search candidate: every actor exact to 4,930, game 0
   deaths), 000010a008 222 @3,158, 0500000441 222 @4,287, 0462080084 223 @3,842.
2. **A shape is in the grid cells of its bounding box by the game's insertion rule, and the side casts test only shapes
   in the cells they visit** (w2; read main+0xe265e0 / main+0xe2edd0 l. 62-90 (the same loop): w = (R - L) + -0.01, 0
   if not positive, columns floor((L - e) / 16) .. floor((w + L) / 16), e = 0.01 if w <= 1e-5 else 0 (main+0x2318c0c,
   0x2319308, 0x2318cf4); rows the same; the bounding box +0x258.. is the union of the shape now and before, checked
   on P-switch 176's box in `mach2cls_trace/2000402800.mem`). So a box with T = 1,376 is in row 85, not 86.
   `solid_reg_cells`, used by `solid_top_cells4` / `solid_box_cells4` / new `solid_side_cells4`; `solid_cells_meet`;
   `SOLID_SIDE_CELLS` (default 1) in solid_side_one for boxes and carrier sides (the side rectangle `cl` it already built
   for the statics). Settles 2000402800 225 @2,910 (right sensor rows 86 only, 154's box row 85: no push in the game).
3. **A throw from inside the Bob-omb's query sees the facing it sets** (w3; bob.h `bob_ev_side_throw_q`; chamber.h
   must call it in `ch_side_launch`: `simwork/solid3/wanted_solid3_chamber.diff`): main+0x1079e20 writes the wall flags
   after the query, and its 0x4000 (vx into the wall, or the wall on the side faced) reads the facing the side throw
   has just set. Settles 2441820200 225 @4,254 / 4,255 (game 0x42000; the model had 0x46000 and turned it round).

| Tree (private copies, `simwork/solid3/`) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap = 171b73b | 4696 (93.9%) | 2735 (91.2%) | 908 (90.8%) |
| **w3 = 1 + 2 + 3 (with the chamber.h edit)** | **4730 (94.6%)** | **2764 (92.1%)** | **913 (91.3%)** |
| w4 = w3 + 4 | 4730 (94.6%) | 2764 (92.1%) | 913 (91.3%) (per-trial identical to w3) |
| **w5 = w4 + 5 (installed, with the chamber.h edit)** | **4730 (94.6%)** | **2764 (92.1%)** | **913 (91.3%)** (per-trial identical to w4) |
| w6 = w5 with 171b73b's chamber.h (the working tree as I left it) | 4725 (94.5%) | 2759 (92.0%) | 912 (91.2%) (none worse than snap) |

w3 against snap: 34 / 29 / 5 trials better, none worse; plain = zero-init on the 3+ and 6-10 sets.

4. **Boxes outside the cells the feet or the head search are not tested** (w4, `SOLID_BOX_CELLS` default 1: the same
   grid as 2; solid_dyn_sort now skips a box as it skipped a top, and solid_head_cast checks the head rectangle it
   builds for the statics). The code visits shapes only through the cells (main+0xe21740 / main+0xe218d0); no trial
   changed.

Of the seven kind-1 inputs, six are exact to 4,930 with w3 (24c4700045, 000010a008, 0500000441, 0462080084,
2000402800, 2441820200). **0104012001 222 @2,537 is not this kind**: Bob-omb 222 leaves spring 134 (which moves 5 px an
update, held or thrown) at 2,536 and keeps a carried sideways step; the game's step at 2,537 is vx + 3.9, the model's
vx + 7.31 (`bob_carry_after` / main+0x12941e0's "keeps the step of what it stood on"; not read further).

5. **The stale-shape rule for tops** (w5, `SOLID_STALE_TOP` default 1, `solid_top_stale_drop`; kept: read, and no
   trial or checker line changes): main+0xe2b3c0 calls main+0xe21f70(core, shape, dir, 1) after its cross tests exactly
   as main+0xe2e770 does for boxes, and a polyline's +0x2e0 bit 2 comes back in main+0xe2c390 (its owner's update); for
   feet on a top whose owner has not updated yet this frame, a top that moved down relative to the sensor by more than
   1e-5 gives no record (the shape is still touched: the carrier's touch list `ftop` and the crush bit are kept). The
   attribute switch at the start of main+0xe21f70 (kinds 7, 9, 8, 0x1c, 0x10, 0x16) does not concern the chamber's tops
   (0, 0x24). w5 per-trial identical to w4 on all three sets.

**Installed in the working tree:** w5's solid.h and bob.h (rates as w5 with the chamber.h edit below; without it the
throw rule 3 is unused). Checkers (`tests.sh`: bob_check incl. the squash dumps, item_check, hit_check, coin_check,
claw_check) on w5: every line identical to snap's, plain and zero-init (and plain = zero). chamber_batch built with
`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1` from w5: per-trial lines identical to the plain build on all three sets.

**Wanted from the parts (solid3):** chamber.h `ch_side_launch`: call `bob_ev_side_throw_q(b, side)` instead of
`bob_ev_side_throw(b, side)` (`simwork/solid3/wanted_solid3_chamber.diff`; measured in w3..w5).

The top rule leaves all seven kind-3 inputs as they were (2200104003 136 @3,263: spring 136 at x 56 embedded 7.8 px in P-switch 154's box, feet
on P-switch 146; the game moves it up 8 at 3,263, the model keeps it; needs the core's records, i.e. a dump with
records of 0x5800, to see which record wins).

## solid2 round (2026-11-15, evening; the collision worker after the ride round)

Read in the code (decomp303 + the recomp's generated C where Ghidra was doubtful), checked on per-update dumps with the
collision cores (`runs/solid2a..g_trace`, profiles 48, 49, 136 at 0x5800). Scratch: `simwork/solid2/` (`bench.sh`,
`tests.sh`, `classify.sh` with `-root` folders, `recs.py`, `shp.py` (the shapes a record names, with +0x2e0 and the
face list), `cslots.py` (the contact-owner slots core+0x330..+0x348 per actor), `core.py`; trees `snap` = 1c6bf19,
`w2`, `w3`, `w4`).

1. **The vertical sequence as the game runs it** (`SOLID_VERT_PORT`, default 1; read main+0xe19390 l. 650-680 and
   832-907, main+0xe1de50 in full, main+0xe1cd80's result bit, main+0x1079e20's +0x658 writer). Feet AND head are cast
   at the place y0 (core+0x308), main+0xe1de50 makes ONE move dy (from y0) out of the two chosen records (only records
   with +3; slots, then +2, then `py + head <= feet place`; -8 limit for a record without +2); y = dy + y0; if dy > 0
   the head is cast again at y, if dy < 0 the feet, and main+0xe1de50 runs again. Replaces the old "feet, then head
   from the feet's place" with its special cases (`SOLID_HEAD_Y0` is now moot).
   **The ceiling flag** (+0x658 0x1000000) is core+0x2b8 & 0x402000: bit 13 is set by main+0xe1cd80 whenever a head
   cast wrote ANY record (pushed through or not) and cleared at the start of every head cast, so it is the LAST head
   cast's; bit 22 is the squeeze. 0x2000000 is core+0x2b8 bit 16: a chosen head record with +3 whose owner is a live
   actor (main+0xe19390 l. 1098-1124). Settles the question left open by the ride round ("which head records raise
   the ceiling flags"): cls610 109d020202 P-switch 166 at 2,788 (feet and head both pushed through at y0, the feet win,
   the head recast from y0 + 8 finds nothing: flag 0, as the game).
2. **The squeeze (bit 22) runs after the final pass's feet and head casts and only when the head holds no record with
   +3** (main+0xe19390 l. 834-886), and it raises the ceiling flag (main+0x1079e20 tests 0x402000). solid.h had
   computed it before the casts and never raised the flag from it. Settles 0a00000000 / 0a00000004 at 2,643 (spring
   238 between P-switches 150 and 154: the head's pushed-through record blocks the squeeze) and is half of kind 1
   (0022780901 at 3,493: the wedged spring's flag 0x1007103 is the squeeze, not a head record).
3. **A box whose owner has not updated yet in this frame drops head and feet records that move the wrong way**
   (`SOLID_STALE_BOX`, default 1; new field `SolidBox.upd`; read main+0xe245d0, 0xe2e260, 0xe2eb10, 0xe318c0, 0xe2c390,
   main+0xe21f70). At the start of every frame the collision system's shape pass sets each listed shape's +0x2e0 to 0
   (main+0xe245d0, then +0x2e0 |= 2 in its slot 6 = main+0xe2e260); bit 2 comes back only when the shape's centroid is
   computed (main+0xe318c0 for a box, main+0xe2c390 for a polyline), i.e. when its owner places it in its update. While
   bit 2 is clear, main+0xe21f70 (called by main+0xe2e770 with param 4 = 1) compares the shape's vertical step (owner
   place + offset + centroid, now minus before) with the sensor's (core+0x2a0 minus core+0x2a8, + the sensor's c now
   minus before) and drops the record ("test, record nothing") when the shape moved up relative to a head (> 1e-5) or
   down relative to feet (< -1e-5). The dumps show +0x2e0 = 6 because they are taken after the frame. Settles kind 1:
   0022780901 (spring 229 at 3,493 / 3,494) and 1300210820 (spring 118 at 3,319 / 3,320) are exact to 4,930.
   **Callers must set `SolidBox.upd`** (the owner's rank on SolidTop.upd's scale): chamber.h `T->rank_item[j]`,
   item_check.c / coin_check.c `order_pos(...)`, bob_check.c 0 (Bob-ombs update after every item). See "Wanted".
   Not done: the same rule for tops (polyline shapes, main+0xe2c390 sets their bit 2): not yet measured. (Done in the
   solid3 round: `solid_top_stale_drop`.)
4. **core+0x2b8 bit 23 (the final main+0xe1de50 took the head) lets every mover test the actor's shapes**
   (main+0xe207b0: the owner's core +0x2ba bit 7 returns "test" before the contact-owner slots are looked at; set at
   main+0xe19390 l. 912 from main+0xe1de50's param 5 = head valid with +3 and chosen; the first pass's bit is cleared at
   l. 825). New `SolidHit.hdec`; the caller keeps it with the actor and leaves `owner_on` 0 while it is set. Kind 2:
   0070128430 P-switch 180 at 2,720 (rider 160 pressed against the one-way ceiling; 160's feet slot still names 180
   from its query at 2,719, but its bit 23 is set: cslots.py, 2b8 0x81601b) now stops under 160's box at 1,548 as the game; the next difference there is 180's vy at
   2,720 (game 5.3125 kept, model 0: main+0x1079e20's other branch for an actor with a +0x6e8 object and vy + +0x258
   > 6, item part). Needs an Item field (`Item.hdec`, chamber_init.h's item blobs grown by 8 zero bytes): "Wanted".

**Rates** (`simwork/solid2/bench.sh`, private copies of 1c6bf19's sim folder; plain = zero-init on every row):

| Tree | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap = 1c6bf19 | 93.2% | 87.9% | 81.2% |
| w2: 1 + bit 22 raises the flag (squeeze still before the casts) | 93.1% | 87.8% | 82.8% |
| w2b: 1 + 2 | 93.4% | 88.3% | 83.4% |
| w3: 1 + 2 + 3 | 93.7% | 90.6% | 89.6% |
| **w4: 1 + 2 + 3 + 4** | **93.7%** | **90.7%** | **89.6%** |

Checkers on w4 (`tests.sh`: bob_check incl. the squash dumps, item_check, hit_check, coin_check, claw_check, plain and
zero-init): every line identical to 1c6bf19's (item_check needs Wanted (c) for that: without the item's own rank every
box is "stale" there and 0110820000 P-switch 156 at 2,898 loses its landing). Patches: `simwork/solid2/patch_mine.diff`
(solid.h, bob_check.c: in the working tree, **with `SOLID_STALE_BOX` 0 until (a) is applied**, so nothing reads an
unset field) and `simwork/solid2/patch_wanted.diff` (the edits below, against 1c6bf19).

**Wanted from the other parts (measured in w4; exact text in `patch_wanted.diff`):**
- (a) chamber.h `ch_shapes`: `b->upd = T->rank_item[j];` on each P-switch box, `b->upd = 0;` on the switch-frame coin
  boxes; then `SOLID_STALE_BOX` 1 in solid.h. coin_check.c: `b->upd = order_pos(&o, now->serial);`.
- (b) item.h: `int32_t hdec;` at the end of Item, `it->hdec = h.hdec;` after both queries (where feet_link is set);
  chamber_init.h's two item blobs grown by 8 zero bytes (CH_INIT_ITEM_SIZE 296); chamber.h
  `#define CH_OWNER_ON(it) ((it)->on_id >= 0 && !(it)->hdec ? (it)->on_id : 0)`.
- (c) item_check.c: after `build_shapes(...)` in the stepping loop `it.upd = order_pos(&o, ser[k]);`, the box's
  `b->upd = order_pos(o, r0->serial);`, and in `owner_on()` return 0 when the record's core+0x2b8 (coll + 0x2c8) has
  bit 23.
- (d) item part: 0070128430 P-switch 180 at 2,720 keeps vy 5.3125 in the game after its head hit (model 0):
  main+0x1079e20's branch for an actor with a +0x6e8 object (+0x120 bit 0) and vy + +0x258 > 6 (l. 169 on), not read.

**w5 (not kept): + main+0xe1de50 l. 261** (`SOLID_HDEC_RESOLVE`, new `SolidBox.hdec` = the box owner's bit 23; in
solid.h, off): equal feet/head slots and the head record's owner's core +0x2ba bit 7 give the head the move.
0420788901 P-switch 162 at 3,160 (178's 2b8 0x81600b at 3,159) becomes exact to 4,930; 21125028c0's first difference
at 4,568 moves from item 180 (y 1,548.06 / 1,548, the same kind) to item 176. Rates 93.7 / 90.7 / **89.5**: one 6-10
trial, 0003021201, goes from "deaths exact" to wrong, but w4 and w5 both leave the game there at 3,397 (item 172 y 1 px,
`runs/solid2h_trace`), so it is a chaotic flip after an earlier difference, not this rule; kept off by the rule that
no rate may drop. Checkers with it: identical to 1c6bf19.

**The mach3 classification's cases with w4** (`simwork/solid2/clsnew_cc_base.txt` / `clsnew_cc_w4.txt`): exact to
4,930 now: 0640004000, 008800c000 (8 px pushed through), 0050100020, 1400274800 (rising thrown item's vy),
1404004081, 2640830080 (item a few px off), 22302ac040 (Bob-omb vy), 1820008194 (Bob-omb dead early), plus kinds 1
(0022780901, 1300210820) and 2 (0070128430 to 2,720's vy, item part (d); 0420788901 with w5). Moved later:
2441820200 3,121 -> 4,255 (Bob-omb 225 x), 2200104003 3,223 -> 3,263 (item 136 y 8 px at x 56), 0003007a85 2,807 ->
4,869, 21125028c0 3,238 -> 4,568. Unchanged: 0520780901 162 @3090 (x 3.8), 34a0420220 126 @2756 and 011222800e 238
@4561 (right wall x 376, y 5.5 / 8), 00108c0001 238 @3403, 10c8420008 166 @3379, 0a40000011 238 @2643, 0000023101 238
@4018, 0080110003 229 @2863 (held, the half ride: kind 4), 0003004009 114 @3885, 000010a008 222 @3158, 0500000441
222 @4287, 34d0400210 224 @3830, 1400a10808 224 @3362, 0402800008 114 @2888 and 0600080800 229 @3347 (note block),
0028012001 108 @3148, 0400510901 108 @3010 and 0000400251 229 @3899 (kind 4: an item set down on a rising spring,
half its step; not started). The same stale-shape rule for tops (polylines; main+0xe2c390 sets their bit 2) is read
but not modelled or measured: the next thing to try, with the 8 px kinds (2200104003, 011222800e) as the first cases.

**Read and found consistent with the model (no change):** main+0xe2f490 (checked against the recomp's machine code:
right `c_right - b <= rel`, left `rel <= -(a - c_left)`, rel = the sensor step minus the shape's centroid step),
main+0xe32260 (head case), main+0xe2e2c0 (the box segment test: faces from the owner's position copy, mask bytes per
face, no direction test), main+0xe20970, main+0xe218d0 (each shape tested once per cast through the touch link),
main+0xe20230 (the link: mask bit 25, record +1/+3, opposite record not on the same shape, moved or pushed beyond
1e-5). The contact-owner slots core+0x330 right, +0x338 left, +0x340 head, +0x348 feet are each the owner of that
direction's record when main+0xe20230 links it, else 0 (main+0xe19390 l. 1572-1693), all skipped (kept) when
core+0x2bd bit 0.

> **2026-11-15, ride round (the collision worker; `solid_query`'s call unchanged).** Read in the code (binary)
> and checked on the dumps. Hand-over and numbers: "Ride round: where it
> stands" just below. **Wanted from the item part** (their files; not edited by me because they were being edited at
> the same time): (a) chamber.h, end of the item update: `c->boxp[q] = c->breg ? c->box[q] : nb[q]` must become the
> owner's place at its previous update, `(px - 8, py, px + 8, py + 16)` (item 3 below); item_check.c `build_shapes`
> likewise (the previous record's x, y; bob_check.c does it, `BOXPREV_PLACE`); (b) item.h `item_step_pre`: the ride
> (`it->x = carry_x + it->x`) must come FIRST, before `item_spring_push` / `item_s0_exec` add the spring push (item 5).
>
> 1. **The ride has one entry point, `solid_ride(top, ntop, box, nbox, on_id, on_box, on_pt, gx, gy, &cx, &cy)`**: a
>    top by main+0xe2c870, a P-switch's box by main+0xe30960 (the same followSegment on the record's segment, 0 = the
>    top face), a pushed-through record nothing. chamber.h had ridden boxes by the plain step `L - pL`, one ulp off
>    whenever `(L + s) - h` does not round like `h + (L - pL)`: the classification's commonest kind ("an item riding a
>    moving P-switch one ulp off": 2201000080 item 172 at 4,016, 0400480100 229 at 3,016, 002a01110f 108 at 2,955,
>    2028400828 114 at 2,994; 2028400828 is then exact to the end). chamber.h now calls it (the item part adopted it).
> 2. **The trailing-sensor contact (main+0xe2e770) compares the actor's step WITH its ride** (`SOLID_CONTACT_RIDE`,
>    default 1): it reads owner +0x234 - +0x308, and +0x308 is the place before the preExecute added the ride
>    (main+0x8d7c70: +0x304 = +0x310, then x += +0x254). The "own step without the ride" (2026-11-15) was a fit to
>    0110820000 222 at 4,013..4,018, which the later "other side has not hit" condition covers (six trials still
>    exact). Settles 002a01110f Bob-omb 221 at 4,448 (thrown, riding spring 140 up inside P-switch 162's box: the
>    trailing left sensor, 7.99 px inside the right face, pushes it out; the model had taken a contact).
> 3. **A box's previous place (`SolidBox.pL..pT`) is its owner's place at its previous update, whether or not the box
>    was registered then** (box +0x298 -> actor+0x196c, as the top's; checked: the dumped last bbox +0x248.. equals
>    (x - 8, y, x + 8, y + 16) of the record before in every registered update of six cls610 dumps up to the switch,
>    `simwork/ride/py/boxprev.py`). Settles cls610 001220c010 Bob-omb 225 at 2,517 (box registered this update, owner
>    moving 1.5 right: the trailing contact's closing test fails and the right face pushes the Bob-omb out). Needs (a).
> 4. **(READ, NOT ON: `SOLID_HEAD_Y0` default 0)** **Feet and head are both cast from the place before the casts
>    (core+0x308), then resolved; if that moved the actor up the head is cast again, if down the feet** ( main+0xe19390 after
>    main+0xe1de50: `sub_7100E1CD80(bg, move > 0 ? 2 : 3)`; the model had cast the head only from the feet's place,
>    which is the "up" recast alone). Settles cls610 0821082402 P-switch 181 at 3,760 (rising into P-switch 150's box:
>    feet and head both pushed through at the start place, main+0xe1de50 takes the head, -8, so the right sensor meets
>    the box's left face and pushes 181 5.37 px left; Bob-omb 224 and spring 229 followed it). 0110820000 item 229 at
>    4,432 (the head meets the one-way ceiling only on the recast after the feet pushed it up) stays exact. **But on
>    the 3+ benchmark it costs (72.8% -> 70.6% on the item part's tree of 15:20)**: it makes pushed-through head
>    records at the start place that the game does not show, e.g. cls610 109d020202 P-switch 166 at 2,788 (rising
>    into P-switch 168's box: model +0x658 0x3000000, game 0) and 002600cc80 122 at 4,343. Not settled: which head
>    records raise the ceiling flags (a line-test pushed-through record does in 0821082402 spring 134 at 3,847 and
>    not, by this reading, in 166 at 2,788; `SOLID_HEAD_PT_NOFLAG` tried, wrong for 134), and whether main+0xe1de50's
>    "both" choice after the up-recast is applied again. Next: dump 109d020202 at 2,786..2,789 with 0x5800 records
>    and read 166's head and feet records; then read main+0xe1cd80's record +1 for the line test.
> 5. **The spring's push is added after the ride** (item.h, (b) above): the preExecute adds +0x254 before the update
>    (vtable +0x48) adds +0x17b0. cls3d 0042108000 spring 238 at 3,269 (riding thrown P-switch 160 beside spring 138,
>    pushed -6.1e-6 each update: x + push rounds back to x at 128.4, then the ride; the game rides first, then the
>    push rounds down): the trial is then exact for every actor. Not the ride's arithmetic.

## Ride round: where it stands (2026-11-15, hand-over)

**Rates** (`simwork/ride/bench.sh`, plain = zero-init on the 3+ set every time; first 5,000 / 3+ deaths / 6-10 blocks):

| Tree | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| cf6d8f3 (start) | 87.4% | 69.0% | 64.9% |
| + 1 (chamber.h rides boxes by `solid_ride`) | 88.4% | 70.5% | 66.7% |
| + 2 (contact with the ride) | 88.4% | 70.8% | 68.1% |
| + 3 (box's previous place; chamber.h edit (a)) | 88.8% | 72.4% | 70.5% |
| + 5 (ride before the spring push; item.h edit (b)) | 88.8% | 72.4% | 70.5% |
| (the lines above: private copies of the tree of 14:45, the item part's edits not yet in) | | | |
| 9c51d68 as committed (SOLID_HEAD_Y0 1, SOLID_CONTACT_RIDE 1) | 89.5% | 70.8% | 67.9% |
| 9c51d68, both off | 89.8% | 72.6% | 68.9% |
| **9c51d68 + this solid.h (HEAD_Y0 0, CONTACT_RIDE 1): kept** | **89.9%** | **72.8%** | **70.2%** |

**Checkers:** bob_check 30 of 30 reference Bob-ombs exact to 4930, squash dumps unchanged (0400000000 3/5,
0004000001 0/5, 0008000048 3/5, 0c00400001 3/5, 0410000080 4/5, 0000100000 5/5); item_check one-step and free-running
unchanged on the six trials (0000000001 8045 / 8046 and 5935 / 8046 as before); both builds identical. With each of
SOLID_CONTACT_RIDE, SOLID_HEAD_Y0, BOXPREV_PLACE alone and together.

**The named cases:**
- Box ride one ulp (2201000080 172 at 4,016; 0400480100 229 at 3,016; 002a01110f 108 at 2,955; 2028400828 114 at
  2,994): **settled** (1). The other "one ulp on a moving P-switch" inputs of cls3d / cls610 need re-classifying with
  the new tree; 0042108000 238 at 3,269 was not the ride but the push order (5).
- 002a01110f Bob-omb 221 at 4,448 (thrown, on spring 140, inside P-switch 162's box): **settled** (2); the trial's
  next difference is Bob-omb 224 at 4,631.
- 001220c010 225 at 2,517: **settled** with (3) (needs edit (a)). 0821082402 224 at 3,760: **settled** (4), next
  difference items at 3,854 (item 128 thrown, state 12). 0d40000600 223 at 2,914: **understood, not mine**: Bob-omb
  223 pinned under the one-way ceiling on spring 229 is not linked into 229's rider list at 2,913 (its y did not move
  and the query did not push it: main+0xe20230 condition 5), so the game gives no ride at 2,914; that is the item
  part's `item_feet_link` / chamber.h `bob_link`, which the item part added the same afternoon; check the case with it.
- **1010000241 spring 238 at 2,504: open.** Read (2026-11-15): the game's first vertical pass did not move the spring
  8 px up (its left record at 2,504 is at y + 7 = 1,356.51, so the sides were cast at the moved place). With P-switch
  164's box where it was at the end of 2,503 (1,344..1,360) the code as read gives a pushed-through feet record
  (main+0xe32260 case 3: E.x 1.7 px right of the box but inside the widened one, depth 10.5 > 8; slot 17 =
  main+0xe2f490 says no: the body's move core+0x190 - core+0x198 is 0 in x, the box did not move; so it is kept),
  which is the model's answer. With the box at 1,349.51..1,365.51 (after 164's own move this frame) the head, cast
  from the same place, is inside the box too and main+0xe1de50 takes it: the game's answer. So the game's query saw
  the moved box, i.e. **P-switch 164 updated before spring 238 in frame 2,504** - against the order pass as read
  (main+0xd5f1f0: both y-sorted, +0x53 = 0 for both, slot 35 = main+0x8d8930 = +0x234 for both, y 1,344 both, ties
  in list order, spring (type 48) before P-switch (49)). Not found: what puts 164 first. Next: log the update order
  in the game at 2,504 (a function-entry trace of 0x13b8430 / 0x13e9040 in sequence; LARECOMP_FNPROF only counts),
  or read whether the note-block launch (the bounce actor's rider pass, earlier in the frame) re-registers an
  item's shapes. **Checked 2026-11-15 (late), neither explains it:** (i) the order keys are y at the start of the frame
  (both 1,344) with 48..74 sorted together, newest first on equal keys: 238 is the newer actor (serial 238 > 164;
  first in the live log at 2,278 against 2,197), so the spring still comes first; (ii) a claw's first half moving a
  held item: neither is held at 2,504 (both state 0, just launched by the note block, which only sets vy:
  main+0x1290900). Next: the order trace at 2,504. Dump: `runs/ridew_trace/1010000241.mem` (48, 49 at 0x5800, updates 2,498..2,506).

**Next for this part (hand-over, context spent):** (1) the head rule: `oracle.py <tag> --dump 48,49 --len 0x5800
--from 2786 --to 2789 109d020202`, read P-switch 166's head and feet records with `simwork/ride/py/recs.py`, compare
with 0821082402 spring 134 at 3,847 (flag raised) and 002600cc80 item 122 at 4,343; find in main+0xe19390 / the
+0x658 writer (main+0x1079e20) what separates them; only then `SOLID_HEAD_Y0` 1. (2) 1010000241: the order trace.
Re-base private copies on 4276910 (switch frame modelled, 92.4 / 84.2 / 74.5) before measuring.

**Still not the game's own rule** (from the list below, unchanged this round): side ties in array order; last frame's
registration order approximated by this frame's ranks; main+0xe312c0's branch with an output record; the 0x60020
squash bits; the partials read only far enough to classify. New this round: the box's centroid step (main+0xe2e770
and main+0xe2f490 take position + offset + centroid, now - last; the model takes L - pL / B - pB, equal for the
chamber's unrotated 16 x 16 boxes but not derived from the centroid).

**Scratch:** `extracted/levels/3V8-C74-BMF/simwork/ride/` (`tests.sh`, `bench.sh` with `SIMDIR=` for a copy of the
sim folder; `py/ridepeek.py`, `py/recs.py` (an item's hit records), `py/boxprev.py`, `py/near.py`; `t/` small query
harnesses; `simC`/`simD`/`simE`/`simF` the benchmarked copies).

> **Interface changes (2026-11-14, late):** `SolidTop`, `SolidBox` and `SolidSide` gained three fields at the end,
> `crush` (bit d: the shape crushes a sensor of direction d when its owner moves into it) and `odx, ody` (the
> owner's step this frame). Zero-initialise them when they do not matter. `SolidHit` gained `hit_owner[4]`,
> `hit_odx[4]`, `hit_ody[4]`, `crush`, read by the new `solid_squash(&hit)`. `solid_query`'s arguments are unchanged.
> The side sensors are now resolved one after the other (see "The squash"), and feet are cast again after a head
> push.
>
> **2026-11-15 (call unchanged, one addition):** `solid_query_f(..., feet_flags, ...)` = solid_query with the
> feet sensor's flags; **item.h should call it with `SOLID_NOMARGIN_SPRING` for a spring** (its core+0x3b8 is
> 0x86000000: bit 31 refuses the margin on another spring's top; P-switch and Bob-omb 0x6000000: pass 0). Until
> it does, a spring lifted or lowered against another spring's top can land on it where the game does not
> (0000000000, held spring 229 over spring 238, 2,863: the first item difference of chamber_check there).
>
> **Later the same night (call still unchanged):** new flag `SOLID_CEIL_OW` (one-way ceiling, the caller's +0x658
> 0x2000000); new `solid_top_dx_at(top, rider_x)` for the ride step (use it instead of `solid_top_dx`); side
> sensors on boxes use `solid_box_ray2` (main+0xe32260); feet and head are cast twice (before and after the
> sides, see "Order of the vertical and side passes"); the trailing-sensor contact leaves the ride out.

> **2026-11-15 (the item worker now owns solid.*; call unchanged):** `SolidSensors` has a new last field `flags`
> (the sensors' attribute flags core+0x3b8: 0x6000000 Bob-omb and P-switch, 0x86000000 spring; bit 31 = no margin on
> a spring's top, the same rule as `solid_query_f(..., SOLID_NOMARGIN_SPRING)`, which stays; bob.h and item.h set it;
> 0 behaves as before). A carrier side's margin now compares the sensor's own move from its place at the last update
> (without the ray's 0.02 back step), so a sensor that did not move gets no margin (items 0000441002 238 at 3,283,
> 0110820000 142 at 3,341). A tile's underside touched exactly by the head counts (`hy >= bot`; 1001000041 P-switch
> 172 at 3,416). bob_check unchanged on the six trials and the squash dumps with all three.

> **2026-11-16 (call unchanged; additions):** THE RIDE STEP IS FOUND AND PORTED (main+0xe2c870, see "Riding").
> New `solid_top_ride(top, hx, hy, &rx, &ry)` (and `solid_seg_ride` for any segment); `SolidHit` gained `gx, gy`
> (the chosen feet hit point, world), which the rider keeps for its next update (`Bob.gx/gy`, `Item.gx/gy`).
> `solid_top_dx_at` / `solid_top_dx` / `solid_top_dy` stay for old callers (chamber.h still uses them for items and
> Bob-ombs: **switch to `solid_top_ride` with the rider's gx, gy**). `SolidSensors` gained `has_g, gx, gy` (the
> rider's last feet hit point; 0 = the old form) for the query's "own step without the ride" (the trailing-side
> contact rule). The box ride (class B, main+0xe30960) is the same arithmetic but not used: see `solid_box_ride`.

> **2026-11-16, second (call unchanged):** the feet's search cells (see "The grid cells"): a top outside every 16 px
> cell the feet search is not tested (`solid_top_in_cells`). Settles item 110 of 0000441002 at 4,797 (task "a top's
> extended ends": the extension is right, the carrier was simply not in the feet's cells).

> **Also (2026-11-16): `SolidTop` gained `int upd`** (the owner's rank in this frame's update order; chamber.h
> must set it, or zero it to keep top[]'s order): two feet hits at exactly the same height go to the shape stood on at
> the last update, else to the earlier-updated owner (main+0xe212b0's equal-distance branch; see "Ties").

> **2026-11-17 (the collision worker; call unchanged, one new header):** solid.h now includes **`solid_static.h`**
> (generated by `solid_static_gen.py` from the heap dump: the game's own static shapes; keep it next to solid.h, the
> snapshot builds need it too). The fixed tiles are no longer a model: feet, head and side casts test the static
> shapes of the game's grid (`SOLID_STATIC_PORT`, default 1; 0 = the old tile model). `SolidTiles` is still taken
> (callers use it for the note-block columns) but no longer decides collisions. **Head width:** a Bob-omb's head
> sensor is a point ({0, 0, 15.9}), an item's has width 8; `SolidSensors` has no field for it, so solid.h takes
> `self_id == 0` (bob.h) as the point head and `self_id != 0` (item.h) as width 8 (`solid_head_hw`). bob.h / item.h:
> please keep self_id 0 for Bob-ombs and nonzero for items, or ask for a `head_hw` field.

**Inventory (2026-11-17):** the 84 course-collision functions went from 0 recorded (all unread) to 26 ported / 35
partial / 23 irrelevant / 0 unread (every one read at least far enough to classify; `inventory.py list "course
collision"` has a note per function). The area functions main+0xe4ef00 / 0xe4f830 / 0xe4fb50 (the block-hit event of
a note block) are partial; main+0xe5bf70 and main+0xe64c00 (4 and 2 entries) unread; the other seven area lines were
marked by an automatic triage, not by this reading.

**Results (2026-11-17):** both checkers unchanged on the six trials and the squash dumps, plain and zero-init builds
identical; the assembled trial (chamber_batch, same bob/item/hit files as the starting point): 75.9% -> 80.8% of the
first 5,000 inputs, 44.0% -> 54.9% with three or more deaths, 35.9% -> 53.0% for 6 to 10 blocks (the static feet
and head alone gave 78.2 / 48.9 / 44.9; the side pass as read the rest). With the other workers' bob.h / chamber.h /
hit.h of 2026-11-15 00:00: 82.5% / 60.2% / 61.6%, plain and zero-init identical.

**Regenerating the static table:** `solid_static_gen.py` (header has the command) from a heap dump; cells x -1..28,
y 78..130. A dump of a trial with blocks hit would show whether used ?-blocks become solid.

> **Interface change (2026-11-17, second round; solid_query's call unchanged):** `SolidSensors` gained `head_hw` (the
> head sensor's half width: 0 Bob-omb, 4 items), `upd` (the mover's rank in this frame's update order on
> SolidTop.upd's scale; enemies 1 << 20) and `gstat1` (1 + the solid_static index of the static shape chosen by the
> feet at the last query, 0 unknown); `SolidHit` gained `gstat1` (to keep for the next query). `solid_head_hw` reads
> head_hw (no more self_id inference). The collision worker made the caller edits: bob.h (`Bob.gstat1`, the three
> sensor fields), item.h (`Item.upd`, `Item.gstat1`, item_sensors), chamber.h (`T->item[e].upd = q` before each item
> update), chamber_init.h (the Bob and Item blobs grown by zeros to the new sizes). New for hit.h:
> `solid_los_blocked()` (the claw's line of sight as main+0xe2d2e0 does it, below).

> **New for the hit worker (2026-11-17, third round; solid.h functions, no struct change):**
> `solid_d83ac0(ax, ay, bx, by)` and `solid_d83c70(ax, ay, bx, by)` are main+0xd83ac0 / main+0xd83c70 exactly (read in
> full): both are the course segment query main+0xe2d2e0 over the **tiles only** (the `actors` flag is 0: no actor's
> shape is tested, not even the one-way wall actors' pieces), the two actors in the ignore list (irrelevant for
> tiles). main+0xd83c70: mask 4 (faces that stop heads: tile undersides), true when the segment from A to B crosses
> one or A lies inside a tile box. main+0xd83ac0: mask 8 (tops), true only when the nearest hit is of kind 0x11 or a
> slope (angle not 0 / 0x80000000): **always false in the chamber**. `solid_tiles_seg(..., mask, &att, &angle)` is the
> query behind both. `solid_actors_seg(ax, ay, bx, by, mask, top, ntop, box, nbox, side, nside, skip1, skip2)` is the
> same query over actors' shapes with two owners excluded (for a query with the `actors` flag; main+0xd83ac0 / 0xd83c70
> do not have it). `solid_los_blocked` (the claw's sight) has both flags. SolidHit gained `sq` (core+0x2b8 bit 22).
> **Squash (read in full, main+0xd827a0 / 0xd822a0):** the up/down test compares the owners' vertical steps with 0.01,
> not 1.1920929e-07, and counts bit 22 (the sides' shapes reach head height) as a head hit; solid_squash does both now.

## The squash path read in full (2026-11-17)

- main+0xd827a0 (sideways) and main+0xd822a0 (up and down, param 2 = 0 from main+0x1290e30, so no camera test):
  see the inventory notes; thresholds 1.1920929e-07 (sideways) and 0.01 (vertical); the up/down test needs feet bit
  0 and (head bits 0x402000: head hit bit 13 or bit 22), core+0x2b8 & 0x60020 clear.
- main+0xe246d0 with main+0x107c8f0 / 0x107c8c0 / 0x107c880: as `solid_crush_bit`, the owner's step taken from its
  +0x6e8 object (+0x108/+0x10c now minus +0x114/+0x118); feet: step > -0.0 (main+0x231880c = 0x80000000).
- Bit 22 (main+0xe19390 l. 834-886) and main+0xe1de50's use of it: ported (`solid_squeeze_test`, `SolidHit.sq`).
- main+0xe1e4a0: nothing on flat surfaces (as before).

**The early-crush cases (dumps `runs/collsq_trace/`, records 0x3000, chamber_check):**

| Input | Game | Model now | First difference |
|---|---|---|---|
| 002a01110f | 222 crushed (die list 3,948; record 3,949: x 149.9749, y 1501.5) | the same update and place (up/down: feet on spring 112's top, head under P-switch 170's box falling 1.0625) | Bob-omb 225 at 4,044: y 1423.2 / game 1422.2, riding spring 229, whose press starts at 4,044 in the game and 4,045 in the model (item part) |
| 2028400828 | 221 crushed at 3,330 (113.86, 1432.46) | not reached exactly | claw 237's hand at 3,131 (250.217 / game 251.037), holding Bob-omb 222 (claw part) |
| 0004000001 | 225 squashed at 2,586, 222 and 223 in its explosion | 225 at 2,586 as the game | Bob-ombs 221..224 at 2,495..2,503: f528 bit 30 (model 8000004, game 48000004; Bob-omb part); 222 and 223 at 2,586 caught in the explosion (hit part) |

Earlier one-update ulp differences of riding items (002a01110f item 108 at 2,955 on P-switch 170, 2028400828 item
114 at 2,994 on 162: x off by 1 ulp for one update, exact again the next because main+0xe2c870 places the rider
relative to the segment): a rounding in the ride inputs (the owner's position copies), not found yet.

## For the other parts (2026-11-17)

- **Item part:** 002a01110f spring 229's press starts one update late (game press 1 at 4,044 after Bob-omb 225 landed
  on it at 4,043; model at 4,045): the rider search main+0x13b9a50 should see 225 at 4,044.
- **Claw part:** 2028400828 claw 237's hand at 3,131 (model 250.217, game 251.037) while holding Bob-omb 222.
- **Bob-omb part:** 0004000001 f528 bit 30 at 2,495 (Bob-ombs 223, 221, 222, 224).
- **Hit part:** 0004000001 222 and 223 knocked out by 225's explosion at 2,586 (main+0x11ff860 case 6 with
  main+0xd83ac0 / 0xd83c70: `solid_d83ac0` / `solid_d83c70`).

**Which contacts reach an owner's callback (main+0xe19390 l. 1570-1690, main+0xe20230; read in full).** After the
last casts, for each direction d (0 right, 1 left, 2 head, 3 feet) of the mover's core, with that direction's chosen
record R: the owner of R's shape gets its contact callback main+0xd848e0(owner, mover) (for a carrier main+0x13db390
through its vtable) when all of these hold:
1. R is valid with +1 and +3 set (a trailing contact record, +3 = 0, never calls; neither does a pushed-through one,
   +1 = 0);
2. the mover's sensor mask word core+0x394 + 0xc d has bit 25 and not bit 0 (in the heap dump only the feet word has
   bit 25: Bob-omb 0x06000000, spring 0x86000000, P-switch 0x06000000; the side and head words are 0: **side and head
   contacts call nothing and join no rider list**);
3. R's owner handle resolves to a live actor and the shape has an owner (not a tile);
4. the opposite direction's chosen record (table main+0x231c060: right <-> left, head <-> feet) is not on the same
   shape;
5. core+0x326 bit 1, or the mover moved along that axis in this query by more than 1e-5 (core+0x2a0 - core+0x2a8:
   x for d < 2, y for d >= 2), or core+0x2b0 (d < 2) / core+0x2b4 (d >= 2) is beyond 1e-5;
6. the mover's core is not already in the shape's rider list for d (+0x300 feet, +0x318 head, +0x330 right, +0x348
   left); it is then linked there, and the callback is made only on that first link. The shape's update clears the
   four lists (main+0xe26230 in main+0xe2c2f0 / 0xe2edd0), so a mover standing on a shape is linked (and calls) again
   in every frame in which the shape's owner updated since the mover's last query.
The core also stores the owner's handle per direction in core+0x330.. (the "contact owners" main+0xe207b0 reads:
`owner_on`). So the rider lists, and therefore the rides of main+0xe2c870, exist only for the feet here.

**The claw's line of sight:** `solid_list_blocked` is not a name; use `solid_los_blocked(ax, ay, bx, by, top, ntop,
box, nbox, side, nside, skip_id)` with A = the item's centre (x, y + 8), B = the hand, the registered actors' shapes,
skip_id the candidate's serial. Differences from hit.h's float crossing: the game counts a segment passing within
sqrt(1e-5) = 0.0032 px of a face's end (main+0x29a2a0 below 1e-5; 11 of 200,000 random segments against a carrier
differ, all such grazes), tops (mask 8) block a segment going down, the static shapes are included, and a hand
point inside a P-switch box counts.

## What solid.h still does not take from the code (2026-11-17), with addresses

- **Ties between two actors' shapes** (solid_feet_cast): the dynamic shapes' visit order. Read: a shape is appended
  at the tail of its cells each time it re-registers (main+0xe265e0, in its owner's update), so for the actor being
  resolved, shapes whose owners update later in the frame (still in last frame's places in the lists) come before
  those that updated earlier this frame. solid.h still uses `SolidTop.upd` (earlier-updated first) and "top vs box of
  the same P-switch: last ridden, else the box"; the second does not follow main+0xe212b0 with a top-then-box list
  (it would keep the top): which of the P-switch's two shapes is registered when is the item part's question. Needs
  the resolving actor's own rank to port.
- **The floor polylines' margin** (main+0xe2b3c0 case 3): allowed when the feet touched nothing at the last update or
  the shape was the chosen feet record then; which of the three overlapping polylines was chosen is not passed back
  (SolidHit has no field for it), so any static ground allows it. The note-block box under it catches the same
  places, so only record +2 can differ.
- **Head width glue** (`solid_head_hw`): self_id == 0 taken as the Bob-omb's point head.
- **The snap-down step and core+0x20** (main+0xe19390 l. 388-650, read 2026-11-17): it runs when core+0x3ac bit 25 is
  clear, the feet were grounded (core+0x2c0 bit 0), vy < 0, (core+0x3b8 & 0x20000002) == 0 and the feet's middle
  moved sideways; it moves y to a surface found by a downward segment query (main+0xe2d2e0) only when that surface's
  angle minus the last feet record's angle is negative (or zero with core+0x326 bit 3): on the chamber's flat
  surfaces the difference is 0 and bit 3 is clear, so it never moves. core+0x20 is then 0, or the angle of the
  surface a short downward query finds (0 for every top face here), or 0x80000000 with bit 25 (clear): **always 0
  here**, so main+0xe321c0 always sends the feet to main+0xe32260 (as solid.h does). Not ported, as it cannot act here:
  the push-out step (core+0x326 bit 0 clear). Not ported: main+0xe1de50's core+0x2ba bit 6 branches,
  main+0xe20230 / 0xd848e0 (the contact callbacks after the query).
- **Rider and contact lists** (main+0xe26fa0, main+0xe270b0, main+0xe30960 / 0xe2c870 for dirs 0..2): side and head
  rides are not modelled (seen as 0).
- The static table is the no-blocks trial's at update 2,400: the ?-blocks of rows 121/123 have attribute 0 there; a
  trial where blocks are hit was not dumped (if a used block becomes solid, it is missing).

## The query's machinery as read (2026-11-17)

**The grid [G] (read main+0xe21740, main+0xe218d0, main+0xe28230; dumped from `runs/heap1_trace/heap_2400.bin`).**
main+0xe21740(core, records, distances, S, E, offset, sensor offset, cx, cy, dir) finds the grid at
`*(*(*(*(actor+0x48)+0x140)+0x90)+0x18)` (here 0x72db86d9a0: origin (4, 6) added to the cell indices, byte +0x28 set
so the size is [2],[3] = 56 x 180, 10,080 cells of 0x48 bytes at +0x20), takes cell (cx, cy) and calls
main+0xe218d0 on it with "touch" = 1; **if that returns a record (some shape of the cell replaced a slot's record), it
returns at once; else it tail-calls main+0xe218d0 again on main+0xe28230's cell** (touch = 0). main+0xe28230 returns a
cell only for a square outside the area's bounds (it clamps 8 px inside, and if the clamped cell holds a solid kind
it builds the out-of-area wall at core+0x80): never in the chamber, whose sensors cannot leave x 48..384.
**The grid holds every shape, the actors' included** (list 0 of a cell; lists +0x18 and +0x30 are empty here): there
is no separate dynamic grid. Within a cell the list is in insertion order: the course's tiles first, then the
one-way wall actors, then the chamber actors' shapes (a P-switch: its top before its box; a spring: its top before
its 0x25 box). How dynamic shapes are re-inserted when they move is not read (main+0xe26430 / 0xe265e0 / 0xe2c390 are
the candidates); solid.h keeps statics first and the actors' old tie rules.
main+0xe218d0(core, records, distances, S, E, offset, sensor offset, cell, touch, dir): for list k = 0, 1 (only when
core+0x180 bit 2), 2 (only when the core's vtable +0x20 says so): for each node (+8 next, +0x10 -> object, object
+8 = shape): with touch, the shape is linked into the core's list +0x108 (bookkeeping for main+0xe1cd80's start,
which unlinks them); the offset (param 6) is used only for kinds 0x11/0x12/0x18 (slopes: none here); then
main+0xe207b0, main+0xe20970, the shape's vtable +0x48; on a hit the slot is shape +0x2e4 (1 -> 2, unless core+0x2b8's
low byte is exactly 1: a feet hit sets 0x1b [seen], so never here), the squared distance of the hit point **from E**,
main+0xe212b0 against the slot's distance, and on a yes the record is stored with +0x14/+0x18 = hit minus the sensor
offset. Returns the last record replaced (or 0).

**main+0xe212b0 (read in full):** new distance > old: yes. New nearer by more than 1.1920929e-07: no. Equal within it:
yes if the old record is invalid or its +3 is clear; else by the priority table main+0x23c8a14 (by kind: 0 -> 9,
1 -> 14, 0x16 -> 15, 0x1b -> 3, 0x20 -> 13, 0x24 -> 3, 0x26 -> 4, 0x2b/0x2c -> 12; kind 0x18 has a special case) a
higher new priority wins; otherwise (when the old record's angle is not the direction's or the new one's is; all
records here carry the direction's angle) no for a new shape without owner (tiles), with +0x269 bit 4, or slot > 4
(one-way walls); else yes only if last update's chosen record in this direction (core+0xa08..) was this shape or a
shape of the same owner, or core+0x1a0 (actor +0x288, 0xff here) matches shape +0x3a8 (0xff: never, since -1 refuses).
So within a slot **the record farther from E wins** (the surface crossed first), and at the end of main+0xe1cd80 the
slots are compared the same way by the distance of the record's place (+0x14/+0x18) from the actor's place
(core+0x308), slots in increasing order: the record that moves the actor most. `solid_prefer`, `solid_offer`,
`solid_choose`.

**Cell visiting order (main+0xe1cd80, read):** right sensor: columns from the high x down, rows up inside; left: columns
from low x up; head: rows from the top down, columns left to right; feet: rows from the bottom up. (Always from E's
end of the ray.) `solid_cell_at`.

**main+0xe25b80 (read):** the attribute word: shape +0x364, except when shape +0x288 and the global *(main+0x2bf8d58)
are set: with its byte +0x28 (P-switch time) kind 5 sub 0, 0x2b, 0x2c, 8 take values from the area's table; with byte
+0x2a bit 0 (the on/off state) kinds 10..0xd and 0x14 are swapped; kind 0x14 / 0xd have further cases. In the heap dump
+0x28, +0x29, +0x2a are 0, and the chamber's window ends when the P-switch fires (4,930): **+0x364 for every shape the
chamber's sensors meet.** (Ported: solid_static.h stores +0x364.)

**main+0xe207b0 (read):** no if the attribute is 0 (the used ?-blocks of rows 121/123 in the no-blocks trial), if
shape +0x2e0 bit 0, or kind 2/3; core+0x180 bit 1 refuses kinds 4..6, 0x21, 0x22, bit 2 allows only those (0 here);
a shape without owner: yes; an owner shape: no when the owner is the actor itself, the actor's carrier
(main+0xe20cc0(core[0x53])), the shape's main+0xe26e80(+0x280) is the actor, owner +0x52 set, shape +0x26c bit 6
without the core's vtable +0x20, or the same +0x32c group; then the owner's vtable +0x178 object: none, or its +0x2ba
bit 7: yes; else no when one of its four contact owners +0x330..+0x348 is the actor's handle (`owner_on`).

**main+0xe20970 (read):** kind 4, 0x21, 0x22 need sensor mask bits; **kind 5 (coins) is refused unless core+0x394+0xc d
bit 4 or 5 or a negative +0x398** (no chamber sensor: Bob-omb dir 3 0x06000000 / 0x40000000, spring 0x86000000 /
0x40200000); kind 0xe head only with conditions; 0x1c by +0x398 & 0x2001000. Then the general flags of shape +0x268
against the sensor's mask words (bit 22 against (+0x398 & 0x600000) == 0x200000: the item rule already in item.h;
bit 23 needs +0x398 bit 21; bits 8/10/14/15/21/25/9/11/28 and +0x26c bit 1 against other mask bits, all clear or
inactive for the chamber's sensors; +0x26b bits 3/6 against +0x39c bits 2/3). Note: the track P-switch's box has
+0x268 = 0x400000, so an item's sensors refuse it; the dropped P-switches' boxes were not dumped.

**main+0xe21f70 (read, called by every shape test with param 4 = 1):** returns 1 ("test, but record nothing") when
the attribute's 0x700000 field is 0 (the actors' 0x25 boxes, 0x08000005, 0x0800002c, 0x0800010b); kinds 7/9, 8/0x1c,
0x10, 0x16 have mask cases (kind 0x16 only for sensors with +0x398 bits 0x10000080: none); then for the head and feet,
unless shape +0x2e0 bit 2 (set, 6, on every shape here), the relative vertical motion test. So: everything with a
nonzero 0x700000 field is tested.

**The box tests [G] (read main+0xe2e770, main+0xe31dc0, main+0xe31e40; the tiles' class 0x29f83c0 has the same box
slots as class B 0x28695f8):** main+0xe2e770: main+0xe21f70 first (1: the test runs for its side effects and the
record is dropped; also dropped for a sensor with both +0x398 bits 0x600000 on a shape with +0x26a bit 6); **a sensor
of zero width (a - b within 1e-5: the Bob-omb's head {0, 0, 15.9}) takes vtable +0x90 = main+0xe31dc0 ->
main+0xe31e40, the plain test, others +0x98 = main+0xe32120**; record +3 = (+0x398 & 0x100) == 0; the trailing-sensor
contact (now with all its conditions: +3, core+0x320 == dir, +0x396 bit 7 clear, shape +0x2f8 == +0x2fc (0 = 0 for
tiles and boxes), **core+0x2b8 bits (dir ^ 1) + 24 and + 30 clear: the other side has not hit in this query**, the
actor's step (actor +0x234 - +0x308) minus the shape's (position + offset +0x2b4 + +0x2d4 now minus before) < 0, and
the sideways step away from the face); then the rider and contact registrations main+0xe26fa0, main+0xe270b0.
main+0xe31e40 is `solid_box_ray` exactly (proper / inside within 8 px (64 = main+0x2319278) / pushed through); the
record's segment is the first face k whose mask byte (+0x400 + 0x18 k) has the direction's bit, -1 for pushed
through; **the face masks only name the segment, they never refuse a hit**: interior faces of a wall count.

**The static shapes (dumped; `solid_static.h`):** in cells x -1..28, y 78..130: 263 + 381 = 644 kept shapes. Rows 80..97:
the walls are one class B box per tile (attribute 0x20100001, slot 5) at x 0..47 and 384..; inside the left wall
0x08100116 2x2 blocks (16..48 x 1328..1360 and 1392..1424, the wall's face there), 0x0810002b tiles (slot 4) at
(32, 1376) and (0, 1392), 0x18100107 at (0, 1376); the 21 note blocks are tiles 0x0810001b (slot 5) at row 83 x 48..384;
**over them three floor polylines 0x10200020, x 48..192, 144..288, 240..384 (overlapping), y 1344, margin 4, feet
only, slot 5**; the ten one-way ceiling pieces (profile 23) at y 1568, x 48..368; five more one-way pieces inside
the left wall (three faces at x 48 for a right sensor, margin 5.8, two heads at 1360, 1424): unreachable. Upper
rows: walls, kind 0xc (0x0810000c) at rows 120/122 x 0..3, 0x0810010a at (48, 1984), 0x08100714 at row 118 x 368..400,
0x08100016 at row 126, one-way pieces at rows 120..123 beside the shafts, and five profile-22 actors' boxes in row 125
(0x100000, slot 5). Dropped (never tested by a chamber sensor): 15 coins (kind 5), 0x08000005, 0x0800002c, the 23
0x0800010b tiles of row 119 (0x700000 field 0) and the 38 attribute-0 tiles of rows 121/123 (the ?-blocks in the
no-blocks trial; a trial with blocks was not dumped), a profile-40 actor's box inside the left wall and a
profile-67 actor's box beyond the right wall.

**The side pass (main+0xe19390 l. 690-830, read 2026-11-17; replaces "the other one from where the first left
it"):** core+0x320 = (x >= x_prev); main+0xe1ee80 for both sides (slopes only: nothing here); **both side sensors are
cast at the same place** (main+0xe1cd80 for the lead side, x < x_prev ? left : right, then the other); a special
segment query when the lead's mask +0x39d bit 4 is set (clear here); main+0xe1f4a0 -> dx, x = x0 + dx, main+0xe1f920
(0 here); **if dx > 0 the right sensor, if dx < 0 the left one, is cast again from x and main+0xe1f4a0 runs again**
(the other side keeps its first record), x = x0 + dx'; then y = core+0x30c + the slope part and feet and head are cast
again. main+0xe1f4a0 (read in full): only records with +3 push (a trailing contact does not); both: the higher slot
wins, equal slots the one with +2 if only one has it, else the middle (core+0x2bc bits 0/1 cancel a middle move);
one: its +0x14; then a slope correction needing a feet angle != 0. `solid_side_one`, solid_query's side block.
This is what holds 00a8013010's P-switch 162 at the right wall at 3,240: pushed right by its left neighbour, the
right sensor is cast again from the pushed place, meets the wall's box (slot 5), which beats the left record (slot 2).

**Named cases (2026-11-17, chamber_check on their dumps):** 00a8013010 (P-switch 162 held at the right wall at
3,240): **settled**, every actor exact to the end (the side recast above). 0400201101 and 2000222001 (thrown items
landing on row 83 one pixel off): **settled**, every actor exact (the floor is now the game's polylines and note-block
boxes). 0010000202 spring 238 at 2,504: **the query is right, its input is not**: given P-switch 164's box as the game
has it after 164's note-block launch in that frame (335.2..351.2 x 1349.51..1365.51, before 1344..1360), solid_query
returns the game's x 359.19882, y 1349.5125, flags 0x1000 (feet pushed through on the first pass, the left sensor
then meets the box's right face from inside and moves the spring 6.3 px right, and the final feet cast from there
misses the box; `simwork/coll/t_0010.c`). The chamber passes the box from before the launch (1344..1360), so the
feet keep the pushed-through hit. Open in chamber.h / item.h: when 164's launch moves its box relative to spring
238's update.

**How a feet hit on the floor is chosen [G]:** the floor polyline and the note block's box both hit at (E.x, 1344),
slot 5, equal distance: the polyline is first in the cell's list and the box's kind 0x1b has priority 3 < 13, owner
0: the polyline stays (the dumps' records: attribute 0x10200020, segment 0). Only the box hits when the feet start
more than 4 px under the top and end inside it (record +2 = 0).

## Which note blocks a landing touches [G] (acc8; read main+0xe2e770's tail, main+0xe26fa0, main+0xe24630)

A note block's tile is a static box (0x0810001b) under the floor polyline. When a box test hits, main+0xe2e770 calls
main+0xe26fa0(shape, core, dir), which links the shape into the core's touch list (+0x128) when the shape has a
callback for that direction (+0x378 feet), core+0x180 bit 0 is clear (it is set for the first vertical pass), and the
shape is not already listed; main+0xe24630 calls the callbacks at the sweep's end. So **every note box the final feet
cast hits is touched, chosen or not** (the polyline wins the record). The box test (main+0xe32260 case 3,
`solid_box_ray2_w`) widens the box by the feet's half width with inclusive ends: with x - foot_w exactly on a tile edge
the tile to the left is hit as well. The model's tiles were floor((x -+ foot_w) / 16), which misses that tile;
solid_feet_cast now adds it when the box test hits (the right end's floor already includes a box starting there).
2040860110 item 124 lands at x 196 on 2,954: the game makes bounce actors for tiles 11 and 12, exact now.

## Ties between feet hits [G] (read: main+0xe212b0; the visit order seen once)

main+0xe212b0(new distance, old distance, core, old record, new record, dir) decides whether a record replaces the
one held: a farther one (squared distance from core+0x308) always does; a nearer one never; at equal distance (within
1e-5... the thresholds main+0x2319590/0x2319508), when the old record is valid with +3 set (nearest-hit mode), the
attribute priority (table main+0x23c8a14 by kind) must not favour the old one, and then the new one wins only if
**last update's chosen record in that direction (core+0xa08..) is the new shape or has the same owner**; otherwise
(including no record last update) it wins only if core+0x1a0 (actor +0x288, 0xff here) is not -1 and equals the new
shape's +0x3a8 (0xff here): never in the chamber. So: the shape ridden last update wins, else the first visited.
Visit order within a cell: taken as the owners' update order (seen: 0000441002, Bob-omb 222 at 4,801, springs 143
and 110 both at y 1360: the game took 143, which updates first by item.md's rule (equal y: newer first)); the cell
list's insertion was not read. bob_check gives that rank (y at the start of the frame, profile, newest first),
item_check its `order_pos`.
A top and a box at the same height (a P-switch's top is level with its box's top): the shape ridden last wins, else
the box ([C] seen: 0110820000 item 229 landing on P-switch 164 at 3,55x took the box). The caller passes a box
ridden last as ground_last = 1000 + its index.
**(acc7, read in the instructions 0xe21458..0xe2146c)** "the same owner" compares the owner (+0x278) of **the old
record's shape**, which the record keeps (core+0xa30 + dir * 0x188 + slot * 0x38) even when that shape has left the
lists: a P-switch's top is replaced by its box on the update after it lands, and a rider of the top then keeps the box
against another shape at the same height. `SolidSensors.last_owner` (on_id of the mover) is used when ground_last finds
no listed shape (2022010001 P-switch 162 at 3,152; 0000510081 spring 140 at 3,217).

## Boxes: the feet test (2026-11-16; read main+0xe2e770, 0xe32120, 0xe321c0, 0xe32260; checked)

main+0xe2e770 calls vtable +0x98 (main+0xe32120) for a sensor of nonzero width (+0x90 for a point sensor);
main+0xe32120 sends dirs 0/1 (and the head unless core+0x3af bit 0) to +0xa8 = main+0xe32260 and the rest to +0xa0 =
main+0xe321c0, which finds the face for the direction (box +0x400 + 0x18 k mask bytes) and **goes to +0xa8 as well
when the face's angle (+0x414 + 0x18 k; top 0, left 0xc0000000, bottom 0x80000000, right 0x40000000) equals core+0x20**
(the ground's angle from the snap-down step; 0 in every dumped update of the items and Bob-ombs [C]), else to the
plain test main+0xe31e40. So the feet on a box top always take main+0xe32260's case 3, now in `solid_box_ray2`: x
widened by half the feet's width, a proper hit when S.y + 4 >= the top's last place and E.y <= T (hit (E.x, T)),
else inside the box (B <= E.y <= T) a hit at (E.x, T) with +2 = 0 (beyond 8 px: pushed through, 8 px below E, not
handled; between 4 and 8 px two shape virtuals +0x88/+0x50 may refuse it, not ported). Settled 0110820000 P-switch
156 at 2,898 (lands on P-switch 174's box 4.6 px inside, its x 0.2 px outside the box). Also gained: squash dump
0000100000 4 of 5 Bob-ombs.

## THE TILE PATH OF THE QUERY (2026-11-16; read; the port started)

**How the cells are searched [G] (read):** main+0xe1cd80 visits the cells of the sensor's rectangle; for each cell
main+0xe21740 finds the static cell (the grid at *(*(*(actor+0x48)+0x140)+0x90)+0x18: origin [0],[1], size [2],[3] or
[4],[5] by a flag, count [6], cells of 0x48 bytes at [8]) and calls main+0xe218d0 on it, then main+0xe28230 (the dynamic
cell of the same 16 px square, clamped to the area) for the actors' shapes. **main+0xe218d0 is the static half: a
cell holds three lists of shape objects (cell +0, +0x18, +0x30; the second only when core+0x180 bit 2, the third when
the core's vtable +0x20 says so), and every entry is tested exactly as an actor's shape: main+0xe207b0, main+0xe20970,
then the shape's own vtable +0x48** (main+0xe2b3c0 for a polyline, main+0xe2e770 for a box); a hit goes to slot
shape +0x2e4 (1 -> 2), replacing the slot's record when main+0xe212b0 prefers it, with record +0x14/+0x18 = hit minus
the sensor's offset. main+0xe25b80 returns the shape's attribute word (+0x364), or for a few kinds (5, 8, 0xa..0xd,
0x14, 0x2b, 0x2c) one from the area's tables (the theme / switch state). main+0xe2d600 (not needed here) is the
segment query of the push-out and snap-down steps.

**So a fixed tile is a shape object** (seen in the hit records, owner handle 0, slot 5):
- the walls: **one class B box per tile** (a distinct shape pointer per wall tile, 0x4f8 apart; a left sensor's
  record is segment 1 = the box's right face, a right sensor's segment 3 = the left face), attribute 0x20100001
  (kind 1, priority 14 in main+0x23c8a14);
- the note-block floor (row 83): **three shapes, seven tiles each** (feet records on segment 0 = the top over x
  48..160, 160..272, 272..384), attribute 0x10200020 (kind 0x20, priority 13);
- **the one-way ceiling rows 98..99 are not tiles: ten one-way wall actors (profile 23) at x 64, 96 .. 352, y 1568**,
  each with a class A' polyline at actor+0x3f0: one segment (16, 32) -> (-16, 32), mask 4 (head only), on position +
  offset (0, -32), margin 4, slot 5 (+0x2e4 = 5), attribute 0x200000 (kind 0, priority 9). The one-way column at
  x = 4 (rows 83..88) is three more of these actors (side faces, attribute 0x8100116), not dumped yet.

**core+0x20 (read in main+0xe19390 l. 390-650):** set by the query itself before the casts: 0 when core+0x3ac bit 25
is clear and the snap-down does not run (no feet sensor, the actor not moving down, ...), the snap-down's found angle
when it runs, 0x80000000 when bit 25 is set (then a short query may set it). It selects, in main+0xe321c0, the
widened box test (main+0xe32260) when it equals the face's angle (feet on a top face: 0 = 0) and the plain one
(main+0xe31e40) otherwise; **a head on a box's bottom face (angle 0x80000000) therefore always takes the plain test:
E.x inside [L, R].**

**Ported so far (`SOLID_OW_PORT`):** the head against the one-way ceiling (`solid_ow_head`, main+0xe2b3c0 for dir 2:
E not below the segment, S lowered by the margin 4 when the sensor moves up and the margin is allowed
(`SolidSensors.ow_margin`: the head touched nothing or a one-way ceiling at the last update), S not above the
segment, the segment lengthened by half the head's width and met by the downward ray from E); the head against
solid tiles uses only the column holding x (the plain box test above). With it both checkers and the assembled
trial on cls40 / cls3d are unchanged (identical first differences), and the 8 px "inside" model of the head test is
replaced by the code's margin of 4. bob_check's tile map had the drop shafts' wall column 3 at rows 98..99 as
one-way; fixed to match item_check and chamber.h.

Also ported (same round, each with both checkers and the assembled trial unchanged): **the feet on the note-block
floor as box tops** (`SOLID_FLOOR_PORT`: main+0xe32260 case 3, a proper hit when S.y + 4 >= the top and E.y <= the
top, else E inside the box within 8 px: a hit at the top), **the sides against wall tiles as box faces**
(`SOLID_WALL_PORT`: main+0xe32260 case 0/1, proper when the start is at most 4 px past the face and E at or past it,
else E inside the box within 8 px: a hit at the face).

**(2026-11-17: all of this is now done by the static shapes, see the top.)** Left to port: pushed-through hits on static boxes (never seen on tiles), the trailing-sensor contact rule for
the wall boxes (main+0xe2e770; with static walls it only matters for a trailing sensor inside a wall), the one-way
column's actors (three profile-23 actors at x = 4, side faces), interior faces of thick walls (the model takes every
solid tile's face; the boxes' face masks +0x400.. were not read for static tiles), the floor groups' exact extents.
The open case 0010000202 spring 238 at 2,504 is **not** explained by core+0x20: in that update the spring rises
(vy 5.5), so the snap-down does not run and core+0x20 = 0 (main+0xe19390 l. 390-402), which selects the widened
test that hits; the refusal is elsewhere. **Needed for a full port: the static shapes' exact geometry**
(the floor groups' boxes, the walls' merging if any) — the dumps only hold actors, and reading the static grid
needs a heap dump (a recomp hook; not done: the shared build must not be rebuilt).

## (SUPERSEDED 2026-11-17: the tile model is gone; the static shapes decide) Fixed tiles over the head: only real undersides, and a head inside by up to 8 px (2026-11-16; model, checked)

The tile model's head test now (a) stops a head only at a real underside, i.e. where the tile below is empty (the
one-way rows 98..99 are one wall: its underside is 1,568, not row 99's 1,584), and (b) also stops a head that is
already inside such a tile by up to 8 px and moving up (pushed out under it). Seen: cls40 0010000202 / 0010000210 /
1010000241 / 0040000810, the drop phase: P-switch 164 falls into the one-way band (1,568..1,600) with spring 126 on its
top, bounces off an enemy at 2,322 (vy 1.75) and on 2,323 the game puts its head back at 1,568 (y 1,558); spring 126
must then not stop at 1,584 (2,336, 2,346). All four now leave much later (2,504 or 2,896). The static tile test
(main+0xe218d0) is still not ported; (b) is the box rule's shape (main+0xe32260: inside within 8 px) applied to tiles.

**Open, next in those inputs** (0010000202 spring 238 at 2,504): pushed 8 px right out of P-switch 164's box on 2,503,
then both launched by the note block; the game has no feet record on 164's box (only a proper left-sensor hit on its
right face, x 351.2 + 8), the model takes a pushed-through feet hit on the box (E.y equal to the box bottom, E.x 1.7 px
outside the unwidened box, inside the widened one). Neither the cells, the ignore list, main+0xe21f70 nor main+0xe2f490
(relative step 0) refuses it in my reading; core+0x20 (which selects the widened test) is 0 at the end of every dumped
update but is reset by the query (0x80000000 when core+0x3ac bit 25, or 0 / the snap-down's angle): a non-zero value
during this query would select the plain test and refuse it. Not settled.

## The feet recast after a head push chooses again (2026-11-16; read main+0xe19390 l. 660-690 and 0xe1de50; checked)

When the head alone is chosen and moves the actor down (dy < 0), main+0xe19390 casts the feet again and calls
main+0xe1de50 once more; if the feet land now, the same choice applies (the lower slot loses: a tile head record,
slot 5, beats an actor's top, slot 2), so the actor stays at the head's place with both flags set. The model had kept
the feet's place. Settles the four cls3d "Bob-omb at 1,556 instead of 1,552.1 under the one-way ceiling" cases
(000000d003, 2200001001 222 at 2,898; 0800000106 222 at 3,446; 0000010b01 221 at 2,933: a Bob-omb launched off a
rising spring into rows 98..99) and cls40 0000041010.

## Pushed-through head records and the trailing contact's place (2026-11-16; read, checked on cls40 dumps)

- main+0xe2e770's trailing-sensor contact reads the actor's place from actor +0x230/+0x234, which during the query
  is still the place after the move (before any cast of this query): a walking Bob-omb's y is 0.1875 below the floor
  there, so "moved down relative to the box" holds even though the feet cast puts it back on the floor. solid_query
  now passes (x0, y_cast) to `solid_box_side_contact` (was: the x after the first side and the y after the feet).
- A head record that pushes through a box (8 px below E, +2 = 0) is kept (`solid_box_ray` k = 3 for dir 2): it sets
  the ceiling flags; whether it moves the actor is main+0xe1de50's choice (a floor tile under the feet, slot 5, beats
  it). Settled: cls40 0010000180 Bob-omb 224 at 2,951 (P-switch 164's box lands over it: game +0x658 0x300200b, no
  sideways jump, a right contact record at the sensor's own point and a pushed-through head record); the same rule
  moved the first difference of 0010000040 and 0000084080 (chamber_check on the cls40 inputs: 8 -> 9 of 40 exact, 7
  first differences later, none earlier).

## (SUPERSEDED 2026-11-17: the floor is the game's polylines and note-block boxes) Fixed tiles under the feet: an exact touch lands (2026-11-16; seen, model)

The tile model's feet test now accepts E.y == the tile top (`y <= top`, as the head already did for undersides).
cls40 0041000002 Bob-omb 223 at 3,338 lands at 1345.5 - 1.5 = 1344.0 exactly (game +0x658 1, vy 0); the model passed
through to the next update. With it 0041000002 and 2000000104 (Bob-omb 221 at 3,988, the "sliding on row 83, the
block launches it" case: it was the same exact landing one update earlier) are exact for every actor in the assembled
trial. The static tile test (main+0xe218d0) is still a model, not a port.

## Feet and head both hit: main+0xe1de50 (2026-11-16; read, the both-hit branch ported; checked)

main+0xe1de50 resolves the vertical pass from the chosen feet record (core+0x880 + 0x38 core[0x3d0]) and head record
(core+0x6f8 + 0x38 core[0x3cc]). One only: that one. Both, with their +3 set (nearest-hit mode, always here): a
slope special case (feet record angle != 0 and a flat ceiling: not met, feet angle is 0 here) is skipped; then **the
record in the lower slot loses** (head slot < feet slot: the feet win; feet slot < head slot: the head wins; tiles
are slot 5, actors' shapes 2); equal slots: if the head's owner's object (+0x278 -> vtable +0x178) has +0x2ba bit 7,
the head (not modelled); the one with +2 (crossed properly) wins over one without; both alike: **the head when the
previous place's y + the head sensor's c (core+0x1d8, default 8) <= the feet record's +0x18**, else the feet. Then
dy = chosen +0x18 - y, and a record without +2 moves the place by at least -8. (Only one: if just the head is chosen
with core+0x2ba bit 6 and a lower slot... see l. 120-135, not ported.) The ground and ceiling flags both stay set
(core+0x2b8 comes from the records, not from the choice). Settled: 0110820000 item 229 at 4,431 (riding P-switch
164's box up into the one-way ceiling: the tile head record, slot 5, beats the box's feet record, slot 2); also
0c00400001 +2 one-step. The model's head is still cast from the feet-adjusted place (the game casts both at core+0x308).

**acc9: `SOLID_HDEC_RESOLVE` 1.** The l. 261 branch (equal slots: the head record's owner's core+0x2ba bit 7, which is
that owner's last query's bit 23 = `SolidBox.hdec`, gives the head the move; read again in the decompile) is on; the
callers set `hdec` (chamber.h `ch_item_shapes`). 0420381901 P-switch 162 at 3,895 (head on spring 180, which hit the
one-way ceiling the update before: 2b8 0x81600b; game y 1,548 = 180's bottom less 10) and 0106d21008 (item 132 at
4,084, the x 56 column) are exact with it.

## Pushed-through feet hits on a box (2026-11-16; read, checked; the first-pass-only fit is replaced)

main+0xe32260 case 3 returns, for feet more than 8 px inside a box, a "pushed-through" record (hit E + (0, 8),
segment -1, +1 = +2 = 0); the model takes it in both vertical passes. Before that, when the feet are more than 4 px
in (d > 16), it asks the box's vtable +0x88 = main+0xe2f490 and +0x50 = main+0xe312c0 and refuses the hit if the first
says yes and the second no. main+0xe2f490 (dirs 2, 3 only): yes when the actor's sideways step relative to the box
(main+0xe21e30's step, taken as E.x - S.x, minus the box's step) is beyond 1e-5 and reaches (right sensor's c - feet
b) to the right or (feet a - left sensor's c) to the left, i.e. 3.9 px for a Bob-omb, 4 for an item; main+0xe312c0:
E inside the box (unwidened). `solid_box_ray2_w(..., side_w, ...)`. So: 0110820000 Bob-omb 224 at 4,609 (first pass,
small relative step: pushed 8 up, its side sensors cast 8 px higher) and 0400000000 Bob-omb 225 at 2,640 (final pass
after a side push of 6.85 px, E.x 0.17 px outside the box: refused) both follow from the code.

## Shapes of an actor that stands on me (2026-11-16; read main+0xe207b0, checked; replaces the `head_nobox` fit)

main+0xe207b0 (the first shape filter of every cast) ignores a shape for a sensor of actor A when the shape's owner's
collision object lists A's handle among its four contact owners (owner's vtable +0x178 object +0x330..+0x348; for
the items that is collision object +0x358.. = **the owner of its chosen feet record at its last query**, seen as the
first slot; the other slots hold -1 / 0 / 3 here). So an actor's sensors pass through the shapes of whatever stands
on it. `SolidTop.owner_on`, `SolidBox.owner_on` (the owner's ground id; 0 none) and `SolidSensors.self_id` (0 =
unknown: no effect); applied to feet (tops, boxes), head and side casts on boxes. item_check fills owner_on from the
itemwB record of the owner at the update the shape is taken from (coll+0x358); bob_check leaves it (Bob-ombs carry no
shapes and no item record reaches +0x358 in ref_trace). Settles 0110820000 P-switch 156 at 4,375 (P-switch 164 stood on
156, so 156's head passes 164's box) exactly as the old `head_nobox` fit did, which is removed.

## The grid cells [G] (read: main+0xe1cd80 l. 120-200, main+0xe2bfe0; checked for tops on the feet)

main+0xe1cd80 stores the sensor's search rectangle at core+0x2c8 + 0x10 dir and visits the cells floor(v / 16) of
it (main+0xe21740 per cell: statics, then the dynamic shapes listed in the cell). The rectangle, for feet and head:
x + a - 0.001 .. x + b at the **current** place only (not the swept span), y from min(now, before) + c to the max,
then feet: 8 more up and (b - a) / 2 more down; head: 8 more down and (b - a) / 2 more up; sides: y + a .. y + b now,
x from min(now, before) + c to the max, the low x widened by -0.001. A shape sits in the cells of its bounding box
+0x258..+0x264 = the union of its box now (+0x238..: the segments' ends, each widened by the margin +0x3e0 along
its inward normal, i.e. **down by 4 for a top**, sideways not at all) and before (+0x248..: the ends only). The
grid insertion itself was not read (taken as floor(edge / 16) of that union). Consequence: the 4 px extension of a
top's ends (main+0xe32dd0) only acts while the feet's own span reaches the top's cell: item 110 of 0000441002 at
4,797 is 0.0026 px inside carrier 258's extended end but the carrier (x 160..175.5, cell 10) is not in the feet's
cells (151.996..159.997, cell 9), so the game lets it fall. Only tops on the feet use the cell test so far; boxes,
side shapes and head casts do not.

Work in progress (2026-11-14). `solid.h` is the model, `bob_check.c` checks it through the Bob-omb. Offsets are v3.0.3;
"main+" = `main.elfless.bin`. **[G]** = general to the game's collision code, **[C]** = this chamber only;
*read* = read in the code, *checked* = the checker agrees bit for bit on the dumps, *seen* = in the dumps only.

## Where the pieces live [G] (read)

- Actor +0x650 -> the enemy's collision object at actor+0x1e30 (vtable main+0x28b8738). Its first virtual (slot 0 =
  main+0x10782c0) is called by 0x12941e0 before the query: it copies the sensor table (collision object +0x1050..
  +0x1070) into the core's sensor records. 0x1078ab0 (its slot +0x20, called first thing in 0x1079e20) sets, per
  sensor, which shape attributes that sensor collides with (core +0x394/+0x398/+0x39c + 0xc * dir).
- The core ("bg collision", vtable main+0x2868ff0) is at collision object +0x10, i.e. **actor+0x1e40**. Its fields
  persist after the query and are in the long Bob-omb dumps (`runs/bobw_trace/`, `runs/bobsq_trace/`), which makes
  the game's own hit records readable: `simwork/bob/slots.py <name> <serial> <from> <to>` prints them.
  - core+0x190: the position being resolved (copy of actor +0x230/+0x234), core+0x198: the previous one (actor
    +0x304/+0x308). core+0x308: the position just before the sensors are cast (after the push-out and snap-down
    steps below); comparing it with the previous dump's position shows what happened before the collision.
  - Hit records: core + 1000 + dir * 0x188 + slot * 0x38, dir 0 right, 1 left, 2 head, 3 feet, 7 slots each. A
    record: +0 valid, +1, +2 "crossed the surface properly", +3 "not the ridden shape", +4 segment index (-1 =
    pushed-through hit), +8 surface angle (0x232d4b0: 2, -2, -0, 0 as floats), +0xc/+0x10 hit point, +0x14/+0x18
    hit point minus the sensor's offset (the actor position that puts the sensor on the hit), +0x20 the owner's
    handle (low 32 bits = its serial), +0x28 the shape, +0x30 the shape's attribute word.
  - core+0x3c4 + 4 * dir: the record chosen per direction. core+0xa08 + dir * 0x188 + slot * 0x38: last update's
    records (core+0x3d4 + 4 * dir their choice): "was this shape my ground last update".
  - core+0x2b8 (copied to collision object +0x2c8, which 0x1079e20 turns into the +0x658 flags): bit 0 feet, bit 1
    head, bits 3/4 right/left ... (0x1b = feet hit, as seen).
- Actor shapes: an item's or carrier's solid shape is an object **inside the actor at +0x1278** (seen for springs
  48 and carriers 70: the hit record's shape pointer is actor+0x1278).

## Reading main+0xe19390 top to bottom (2026-11-15, started; not ported yet)

Line numbers are those of `extracted/decomp303/00e19390.c` (Ghidra, 1709 lines). Reading so far:

1. (l. 76-90) Nothing unless core+0x184; core vtable +0x30 clears the records (main+0xe1bfe0); if core+0x2c5 bit 0
   the actor is put back at its previous place (+0x230 = +0x304); core+0x190 = actor +0x230/+0x234, core+0x198 =
   +0x304/+0x308, core+0x1a0 = actor +0x288.
2. (l. 90-290) The four sensor records (pointers core+0x1a8.. = param_1[0x35..0x38]) are copied to core+0x1c8..
   (param_1[0x39..0x3c]); when core+0x185 or core+0x326 bit 2, the replacements param_1[0x49..0x4c] are used.
3. (l. 290-375) **Push-out** (core+0x326 bit 0, not set here): for each direction 0..3 the segment query
   main+0xe2d2e0 from the sensor's middle at the previous place (core+0x2a8 -> core+0x198) to the current one
   (core+0x2a0 -> core+0x190), mask 1 << dir, ignore list = the actor; a hit of kind 1/2/4/8 moves the place by the
   hit point minus the sensor's offset +- a small constant (main+0x233a3f4 / 0x233a3fc).
4. (l. 375-650) **Snap-down** (core+0x3ac bit 25 clear, a feet sensor, core+0x2c0 bit 0, the actor's vy < 0,
   (core+0x3b8 & 0x20000002) == 0, the feet's middle moved sideways (or core+0x326 bit 3)): segment queries
   main+0xe2d2e0 with masks 8 then 4 (and their "first hit" variants), the reach max(core+0x1038, a constant
   from main+0x23388c8.. times the feet's half width + 0.01).
5. (l. 652) core+0x308/0x30c = the place after 3 and 4. **The ride is already in the actor's place here**: the
   query does not add it, and neither do main+0x12941e0 (its only calls before the query are the collision
   object's slot 0 = main+0x10782c0, which copies the sensor table and sets core+0x290.., and main+0x1079e20, which
   only lifts y by main+0x2318c0c for a query in a special mode) nor main+0x1079e20 itself. The ride is therefore
   applied before main+0x12941e0, outside the core: either in the move main+0x1290e30 or by the owner of the top
   moving its riders in its own update (the A' shape's vtable main+0x285c970 slots read so far, 0xdd0cd0..0xdd18c0,
   0xe2bf30, 0xe2bfe0 (the shape's bounding box), do not write actors' places). Next to read: main+0x1290e30's
   path that reads collision object +0x1074 and what else writes +0x230 before the query.
6. (l. 655-705) Feet (3) and head (2) cast (main+0xe1cd80), resolved by main+0xe1de50, cast again once if it moved;
   main+0xe1e4a0 (feet and head both hit: the squeeze search); the sides: main+0xe1ee80 for the leading then the
   trailing side, main+0xe1cd80 for each.
7. (l. 705-830) A side segment query loop (main+0xe2d2e0, l. 737-755), main+0xe1f4a0 and main+0xe1f920 resolve
   the sides, repeated once (l. 800-820); then (l. 827) y = core+0x30c + the sides' y part: the height reset.
8. (l. 832-910) Feet and head cast again, main+0xe1de50 (with recasts l. 889-902), main+0xe1e4a0 again.
9. (l. 915-935) All four sensors cast again in some cases (l. 920-933); (l. 1132) main+0xe1fc00 for both sides;
   (l. 1570-1660) the owners' contact callbacks (main+0xe20230 per direction, main+0xd848e0 with the shape's owner).

**Settled 2026-11-16:** item 229 of 1001000041 at 4,503 (carrier 260's left face coming onto a still sensor) is not a
moving-face rule: **an item is never stopped by a carrier's side shape.** main+0xe20970 (the second attribute filter,
read) refuses a shape whose +0x268 has bit 22 to a sensor whose mask word core+0x398 + 0xc dir has (& 0x600000) ==
0x200000. The carriers' side shapes (+0x1a28, +0x1e50) have +0x268 = 0x500000; an item's sensors have that mask word
= 0x200000 in every dumped update except a P-switch in state 14 (and 6 updates of held springs); a Bob-omb's is 0. No
item has a side record on attribute 0x8200026 in the six trials. item.h passes no SolidSide unless P-switch state 14.
(The carrier's 0x25 box is ignored by every sensor: main+0xe21f70, attribute & 0x700000 = 0.)

Not read yet (2026-11-16: main+0xe1de50 now read, see "Feet and head both hit"): 0xe1e4a0, 0xe1f4a0, 0xe1f920, 0xe1fc00 in full, the conditions of 7-9, and how a
moving face meets a sensor that did not move (main+0xe2b3c0's side path).

## One query, in order [G] (main+0xe19390; read)

1. core vtable +0x30 (main+0xe1bfe0): clear all hit records (after saving last update's).
2. If core+0x326 bit 0: push-out: each of the four sensors is tested with the segment query 0xe2d2e0 and the
   position is moved out of what it overlaps.
3. Snap-down (only if the feet were on the ground last update (core+0x2c0 bit 0), vy < 0 and the feet's middle
   moved sideways by more than 1e-5): a downward segment query from max(y_now, y_prev) + feet.y + 7 to min(...) -
   max(core+0x1038, f(width) + 0.01); a hit moves y to the hit - 0.001 (flag 0x800), so the feet cast below
   lands exactly. Then a short query records the ground's kind in core+0x20 (0x80000000 = none).
4. core+0x308 = position. **Feet (dir 3) and head (dir 2) are cast** (main+0xe1cd80, below), resolved
   (main+0xe1de50: dy = chosen record's +0x18 - y, at least -8 unless record +2), applied; if dy moved the actor
   the cast in that direction is repeated once.
5. main+0xe1e4a0: feet and head both hit (squeezed): a sideways way out is searched; the result is added.
6. Sides: the one the actor moves towards first (core+0x320 = 1 if x < x_prev), main+0xe1ee80 then e1cd80 for each,
   resolved by main+0xe1f4a0 / e1f920, repeated once if it moved; then feet and head are cast again at the final
   position.

## Casting one sensor [G] (main+0xe1cd80; read)

- Sensor records (pointer at core+0x1a8 + 8 * dir; for dir < 2 a replacement at core+0x360 + 0xc * dir when
  core+0x390 + dir is set): three floats {a, b, c}: for the feet / head a horizontal segment x + a .. x + b at
  y + c; for the sides a vertical one y + a .. y + b at x + c. A Bob-omb: feet {-4, 4, 0}, head {-4, 4, 15.9},
  sides y + 3 .. y + 8 (14.9 under the parachute) at x -+ 7.9.
- **One ray per sensor, between the sensor's middle in the last frame and its middle now.** Its start S is first set
  back by 0.02 times the side's unit vector (table main+0x231bea0: right (1, 0), left (-1, 0), up (0, 1), down (0, -1)),
  so a sensor that did not move still has a ray 0.02 long. The width of the sensor enters only through the shapes (below).
- The 16 px cells searched: the sensor's span over both positions, widened by -0.001 on the low x side; feet: 8 px
  more upward and half the width (4) more downward; head: 8 px more downward and half the width upward. Each cell's
  static list (tiles) is tested first (0xe218d0), then the dynamic list (0xe28230 -> actor shapes).
- A shape is tested only if 0xe207b0 and 0xe20970 (attribute filters) pass; its vtable +0x48 does the test. A hit
  goes to slot `owner +0x2e4` (2 for the chamber's springs and carriers) and replaces the slot's earlier hit when
  0xe212b0 prefers it (by the squared distance from the ray's start).

## The polyline shape (class A, vtable main+0x2869520; the item/carrier shape main+0x285c970 derives from it) [G]

Test main+0xe2b3c0 (read; the spring's case *seen* in the hit records):

- Fields (offsets into the shape): +0x290 -> its position now, +0x298 -> the position at the last update,
  +0x2b0/+0x2b4 an offset added to the position now, +0x2b8/+0x2bc to the previous one; +0x3c0 segment count,
  +0x3c8 -> segments now; +0x3d0 / +0x3d8 the previous segments; +0x3e0 a margin (4.0 for a spring); +0x268 (int);
  +0x26a bit 6; the attribute word (main+0xe25b80; spring 0x8200024, carrier 0x8200000; low byte = kind).
  A segment (0x18 bytes): +0 byte, the directions it stops (bit = dir: 8 = feet only), +4 x0, +8 y0, +0xc x1, +0x10
  y1 (relative to position + offset), +0x14 its angle.
- The spring's shape: **one segment, the top, (-8, 13.5) -> (8, 13.5), feet only** (so it never stops a head or a
  side), position offset (0, -1) on a position that the spring keeps at its own y + 1 - press. The top is
  y + 13.5 - press (+0x16ac).
- For a feet ray from S (start) to E (end):
  1. the segment is chosen by E (several segments: by x); E must not be above the current segment's line
     (cross product > 0 -> no hit);
  2. the previous segment is chosen by S; the two indices may differ by at most 1;
  3. **margin**: if the shape's margin (+0x3e0) > 0, the sensor's attribute flags allow it (bit 30 clear, and bit 31
     clear or the shape's kind is not 0x24 = '$', the spring), the segment is horizontal, and (the shape was this
     actor's ground last update, or shape +0x268 < 0, or core+0x2c0 bit 0 is clear), and the sensor moved down
     less than the segment did (E.y - S.y < segment's dy... strictly: `E.y - S.y < seg_y_now - seg_y_prev`):
     S.y += margin;
  4. S must not be below the previous segment's line (cross product < 0 -> no hit);
  5. main+0xe21f70 decides "ignore / test" from the attribute and the relative motion;
  6. each segment for this direction, **extended at each open end by half the sensor's width** (main+0xe2ccf0 ->
     0xe32dd0: a horizontal top whose neighbours do not also stop the feet is extended by 4 px each side for a
     Bob-omb), is intersected with the upward ray from E (main+0x29a4a0, closest distance < 1e-5); the nearest hit
     to S is kept: hit point = E + t (0, 1), i.e. (E.x, segment y).

## The box shape (class B, vtable main+0x28695f8) [G] (read; which shapes use it here is not known yet)

Test main+0xe2e770 -> +0x98 (main+0xe32120) -> +0xa0 (main+0xe321c0), or +0xa8 (main+0xe32260) when the shape's
id for this direction equals core+0x20 (the ground found by the snap-down step). Box now +0x238 L, +0x23c B,
+0x240 R, +0x244 T; previous +0x248 L', +0x24c B', +0x250 R', +0x254 T'. Feet: E.x in [L, R]; hit at y = T when
S.y >= T' and E.y <= T; else if B <= E.y <= T a hit at (E.x, T) when (E.y - T)^2 <= 64, otherwise a pushed-through
hit 8 px below E. The riding variant widens x by half the sensor width and accepts S.y + 4 >= T'.

## Riding [G] (read: main+0x8d7c70, 0xe2c2f0, 0xe2c870; checked on the six trials and the squash dumps)

**Where:** the rider's move is not done in the rider's update. 1. The shape's own update, main+0xe2c2f0 (called in
its owner's update; it is in fn48/49/70/36.txt), calls main+0xe2c870 four times, with its rider lists at shape
+0x300 (dir 3, feet), +0x318 (2, head), +0x330 (0, right), +0x348 (1, left). 2. main+0xe2c870, for each rider core in
the list: the rider's chosen record for that direction (core + 1000 + dir * 0x188 + 0x38 * core[0x3c4 + 4 dir]) must
be valid, its owner handle must resolve, its shape (record +0x28) must be this shape; then with the segment of record
+4 (now from +0x3c8, before from +0x3d8; index < 0: adds 0) it computes the step that keeps the record's hit point H
(+0xc/+0x10) at the same distance along the segment (scaled by |segment now| / |segment before|; beyond the near end
the overshoot is kept) and **adds it to the rider's actor +0x254 / +0x258** (times shape +0x368; zeroed by shape
+0x268 bits 0 / 1; skipped if shape +0x268 bit 3 and not core flag bit 27, or core +0x394 + 0xc dir bit 28).
3. The rider's preExecute (vtable +0x40: the enemy base main+0x128a2d0 -> main+0x8d7c70) does **+0x304 = +0x310 (the
place at the end of its last update), then x = +0x254 + x, y = +0x258 + y**, before the update (+0x48) runs; actor
+0x674 keeps a copy of +0x254/+0x258 (main+0x128a2d0, before the add), which is how the ride is read in the dumps;
main+0x1079e20 clears +0x254 during the query. `solid_seg_ride` is main+0xe2c870's arithmetic in its order
(checked: item 108 at 2,366 of 0000000001 gives 1.6849976 / 0.3375244 = the dump's +0x674 / +0x678).

Consequences: the ride of a claw-held spring's rider is right without the claw's first place (the shape's update
runs in the spring's update with the shape's own position copies); the "segment end on the rider's side" fit and
the few-ulp gap on a sliding P-switch were both this formula. The same mechanism moves a rider touching a shape with
its side or head (lists +0x330/+0x348/+0x318): **not modelled yet** (the chamber's side shapes are the carriers').
The [G] ordering rule that follows: the ride a rider gets at frame t is what the shapes' updates added since its
query of frame t - 1 (an owner that updates after the rider adds its frame t - 1 step, read against the rider's
frame t - 1 records). The chamber's tops' owners update before their riders (lower y), so this is the same frame.

**Which shape update rides a rider, and a top's "before" between its owner's updates (acc9, 2026-11-16; seen in a
0x5800 dump, `runs/acc9e_trace/000300d285`, and follows from the paragraph above).** A spring's shape keeps its own
copies of the place now and before (shape +0x290 -> actor+0x1a70, +0x298 -> actor+0x1a7c), written in the owner's
update after its move: at the end of 3,921 spring 238's are now 1474.09 (= y) and before 1463.21 (= +0x308, the place
at the start of that update). So while an owner has not yet updated in a frame its top's step is its last update's
step, not 0: chamber.h's tops took "before" = the end of the last frame, i.e. no motion (`CH_TOP_PREV`: now the end of
the frame before last, `ChItem.psx/psy/pspress`; claw-held owners keep the old rule, as seen). And a rider gets the
step of the first of its owner's shape updates after its own query, once: 000300d285 P-switch 170 at 3,923 (spring 238
updated after 170 in 3,922 and before it in 3,923: the game's 170 gets 238's 3,922 step, 5.125, not its 3,923 step;
the shape update consumes the rider). chamber.h, for an item owner (`CH_RIDE_ORDER`): its update of the last frame if
that came after the rider's (`ChItem.prank`, the last frame's rank), else its update of this frame if done, else
nothing; carriers and claw-held owners as before (not checked). This is how two items overlapping in the x 56 column
behave: 000300d285 (P-switch 170 put 10 px up onto rising spring 238's top at 3,922: the margin test against where the
top was, then the ride), 3008a64002 (spring 238 on P-switch 178's box, 3,961), 0284160406 (spring 238 at 3,713, x 0.75
px: the ride order alone) are exact to the flip or the end. Not read: main+0xe2c2f0's handling of its rider list (that
a rider is taken once is what the game's numbers show; the list's code is not read).

**A pushed-through feet record gives no ride (2026-11-16; read in main+0xe2c870 / 0xe30960: segment index < 0 adds 0;
checked):** `SolidHit.gpt`, `Item.on_pt`, `Bob.on_pt` (the checkers read it from record +4 < 0). cls3d 0400002100 and
1402000004 spring 238 at 2,641 (pushed 8 px up out of P-switch 152's box, whose box had just come on with its last
place elsewhere: the model added the box's jump as a ride).

**Side and head contacts (2026-11-16; seen, partly read): no ride.** main+0xe26fa0 registers a rider in a shape's list
for direction d only outside the first vertical pass (core+0x180 bit 0 clear), when the sensor mask core+0x394 + 0xc d
bit 0 is clear and the shape has a callback for d (+0x378 feet, +0x380 head, +0x388 sides: the P-switch box and the
carriers' sides have side callbacks). Yet in the Bob-omb dumps ~60 updates follow a side contact (chosen side record in
slot 2) with an owner moving 0.8 or 1.5 px sideways, and the ride (+0x674) is 0 in every one; there are no head
contacts. So the side and head lists move nobody here; the model applies no side or head ride. (Why the side lists
give 0 is not read: main+0xe30960 / 0xe2c870 for dirs 0..2.)

Older notes (superseded by the above):

**The step's float form** (checked on every ride of the six trials except those on a claw-held spring,
`simwork/bob/rideform.py`): the world position of the segment's end on the rider's side (x1 when the rider's x at
its last update is right of the shape's position, else x0), now minus before: `((x + ox) + e) - ((px + pox) + pe)`;
y likewise. A plain position difference is wrong by an ulp when the owner moves by a non-dyadic step (a P-switch
sliding at 0.8 gives 0.8000183 / 0.7999878). Applied before the move in every state (bob.md). **Claw-held owner:**
the claw writes the spring's position twice a frame (its update and its second half), so the shape the rider
meets is at the claw's first place; the ride then is that place's step, which the checker cannot rebuild from the
end-of-frame dumps (0000000000, Bob-omb 225, 3,119..3,121): needs claw.h's first-pass place.


`simwork/bob/ride.py`: when a Bob-omb's ground last update was an actor's shape, its place before the collision
(core+0x308) is its previous place **plus the shape's step**, in the walking path (where the move adds the step
read from collision object +0x1074/+0x1078) and equally in the "pressed on a spring" path of the move, which adds
nothing (423 + 198 cases of 444 + 221; the rest are first updates of a press and a carrier on the vertical part
of its track). For a spring the step is the top's: the spring's step minus the change in its press.

## The chamber's actor shapes [C] (seen in `runs/bobsq_trace/`, `simwork/bob/shape.py <file> <serial> <update> [offset]`)

| Owner | Shape | Class | Segments / box | Offset | Attribute |
|---|---|---|---|---|---|
| spring 48 | actor+0x1278 | A' (0x285c970) | top (-8, 13.5) -> (8, 13.5), feet only | (0, -press) | 0x8200024 |
| carrier 70 | actor+0x1278 | A' | top (-7, 16) -> (7, 16), feet only | (0, 0) | 0x8200000 |
| P-switch 49 | actor+0x1278 | A' | top (-8, 0) -> (8, 0), feet only | (0, 16) | 0x200000 |
| P-switch 49 | actor+0xdb8 | B (0x28695f8) | box x - 8 .. x + 8, y .. y + 16 (four faces) | | 0x100000 |
| carrier 70 | ? | ? | a side (left sensor records with attribute 0x8200026, 2 in 0000000000) | | 0x8200026 |

All have margin 4, +0x2e0 = 6 (bit 2: main+0xe21f70's relative-motion check is skipped, so the shape is always
tested), +0x2e4 = 1 or 2 (hit records go to slot 2). The P-switch's box follows the P-switch (box = x -+ 8, y .. y +
16) only while it is in state 0 after its first landing; in the air and in state 12 it stays where it was last
put (2300..2440 and 3600..3640 of 0110820000). The checker takes a box as registered when it is in step with its
P-switch; when the game really registers or unregisters it is the item part's question.

The tiles' records (slot 5, owner handle 0): walls 0x20100001, the floor (note blocks' tops) 0x10200020, the
one-way column 0x8100116, and 0x810002b; note-block bounce actors' shapes go to slot 3 (0x810001b).

## What the query model does (solid.h) and how sure each part is

- Actor tops (SolidTop): solid_top_feet() is main+0xe2b3c0 for a one-segment feet-only shape, operation for
  operation (cross products, margin, the previous segment, the segment lengthened by half the feet's width, the
  ray-segment primitive main+0x29a4a0 ported from its machine code). **Checked**: with it the touching updates went
  from 583/659 to 651/659 (0000000000) and 805/995 to 970/995 (0110820000).
- Riding: a rider is first moved by its last ground's step (`solid_top_dx/dy`: the segment's world position now minus
  before), also in the "pressed on a spring" path. **Checked** on the spring and carrier rides of the six trials.
- Boxes (SolidBox): solid_box_ray() is main+0xe321c0 for the four directions (read; right/left sensor cases
  checked on the P-switch side hits of 0110820000 and 0000441002).
- Fixed tiles: still a model (the highest tile top crossed by the feet, the lowest underside crossed by the head,
  the nearest face crossed by a side sensor over the sensor's rows). Side sensors start 0.02 back (as the game's
  ray does), so standing against a face sets the wall flag.
- Of several hits for one sensor the one that moves the actor farthest is kept (main+0xe212b0 and the end of
  main+0xe1cd80; ties not handled).
- Not modelled: the push-out step, the snap-down step (only runs after a sideways move while grounded; with flat
  ground it changes nothing that the feet cast does not), the squeeze search main+0xe1e4a0 (feet and head both
  hit), the riding box variant, pushed-through feet/head hits on boxes, slopes.

## More shapes the chamber's actors carry [C] (seen, `runs/bobsq_trace/`)

Every item and carrier holds several shape objects (vtables 0x285c970 = A', 0x28695f8 = B); the owner pointer
(shape +0x278) is the actor, +0x2e0 = 6 while the shape is registered (0 when not):

| Owner | +0xdb8 (class B box) | +0x1278 | +0x1a28 | +0x1e50 |
|---|---|---|---|---|
| carrier 70 | x -+ 8, y .. y + 15, attribute 0x25 | top, feet only | right side x + 4, y .. y + 16, stops a left sensor (mask 2), 0x8200026 | left side x - 4, stops a right sensor (mask 1), 0x8200026 |
| spring 48 | x -+ 8, y .. y + 15, attribute 0x25 | top | | |
| P-switch 49 | x -+ 8, y .. y + 16, attribute 0x100000 (solid on all four faces) | top (0x200000; +0x2e0 = 0 at times) | | |

A box with attribute 0x25 has (attribute & 0x700000) == 0, so main+0xe21f70 ignores it for the sensors: it is not
solid to a Bob-omb's sensors. **The carrier's two sides are not in solid.h yet** (they are one-segment vertical
shapes; solid_top_feet() only does horizontal tops): they stop a Bob-omb beside a carrier (records with attribute
0x8200026 in 0000000000).

## The squash before the switch [G] (read; **checked on 5 of 5 deaths, 0 false in 7 trials**)

**Correction of the earlier note:** it is not main+0xd853f0 / vtable +0x2e8. Logging the callers of the death
function in the game (`oracle.py <tag> --fnprof 136 --env LARECOMP_FNPROF_BT=700128f500 <name>`, grep `fnprof-bt`
in `runs/<tag>_server/log.txt`) gives main+0x128f500 called from main+0x1290e30 at 0x1292680 (0400000000: after
the sideways test main+0xd827a0) and at 0x1292724 (0004000001: after the up-and-down test main+0xd822a0), cause
0xd, kind 5 from the profile's table. Both tests run right after the collision query in the same update; the
death clears the hit records, which is why the dumps show none.

The tests (`solid_squash`):
- **Sideways** (main+0xd827a0): this query's right sensor (core+0x2b8 & 0x41000000) **and** left sensor (&
  0x82000000) both hit; if both hits are other actors' shapes with different owners, the owners' sideways steps
  differ by more than 1.1920929e-07 (owner position now - at its last update; same owner: no squash unless a shape
  flag +0x26c bit 3/2, clear here); neither shape has +0x269 bit 7; and core+0x324 bit 1 or bit 0 is set.
- **Up and down** (main+0xd822a0): feet (bit 0) and head hit, the same owner test on the vertical steps, core+0x324
  bit 2 or 3. (Its extra conditions: not (0x2b8 & 0x60020), head flags 0x402000 or the argument; a camera check
  at the end; core+0x2bc bit 2: not modelled.)
- **core+0x324** is set by main+0xe246d0, called from the shape for each hit it reports: bit d when the shape has
  +0x268 bit 16 + d, or its owner's callback says the owner moves into the sensor: +0x3a0 = main+0x107c8f0 for the
  sides (owner's carry object +0x108 - +0x114, i.e. its x step, < 0 for the right sensor, > 0 for the left),
  +0x398 = main+0x107c8c0 for the head (y step < 0), +0x390 = main+0x107c880 for the feet (y step > -0.0).
- Which shapes crush [C] (callback pointers read in the dumps): **the P-switch box (all four: 0x107c8f0, 0x107c8c0,
  0x107c880) and the carriers' two sides (0x107c8f0)**; not the tops, not the carriers' or springs' 0x25 boxes, not
  tiles. So a Bob-omb is squashed between a moving P-switch box or carrier side and anything else on the other side
  (a wall, a carrier side, a P-switch, a spring's top under a falling P-switch). That is why every early death needs
  a dropped P-switch.
- The five dumped deaths (`runs/bobsq_trace/`, `runs/bobsq2_trace/`; the checker's `-root
  extracted/levels/3V8-C74-BMF/simwork/bob/sqroot` links them):

  | Input | Bob-omb, update | Squash | Between | Death place |
  |---|---|---|---|---|
  | 0400000000 | 225, 2642 | sideways | P-switch 152's box (still), carrier 258's left side (moving left) | exact |
  | 0004000001 | 225, 2586 | up/down | spring 238's top (rising) under P-switch 168's box (falling on a carrier) | exact |
  | 0008000048 | 221, 3663 | sideways | P-switch 166's box, carrier 258's left side | exact |
  | 0c00400001 | 224, 3271 | up/down | P-switch 150's top, P-switch 176's box falling | exact |
  | 0410000080 | 221, 2981 | sideways | the left wall, P-switch 152's box moving left | exact |

  No squash is predicted in the six reference trials (to 4930) nor in 0000100000 (2900..3700). The other deaths
  on those updates are Bob-ombs caught in the squashed one's explosion (not modelled here).
- Needed to get the places right, and read in main+0xe19390 / 0xe1f4a0: the side the actor moves towards is
  resolved first and the other is cast from there; when both hit, the record in the higher slot wins (tiles 5,
  these actors' shapes 2) and equal slots give the middle of the two places; when a head hit pushes the actor
  down the feet are cast again; when feet and head both hold, the feet's place is kept (seen in two deaths; the
  rest of main+0xe1de50's rule for that case is not read).
- main+0xd853f0 (the world-state test, crush.md) is a different test; its notes above stay as read.

## The trailing sensor's contact with a box [G] (read in main+0xe2e770; checked once)

After a side hit on a class B box: if the sensor is the trailing one (main+0xe19390 sets core+0x320 = 1 when x >=
x_prev: the left sensor while moving right, the right one while moving left), the actor moved down relative to
the box (`(y - y_prev) - box dy < 0`) and away from the face (`(x - x_prev) - box dx` > 0 for the left sensor, < 0
for the right), the record is replaced by a contact at the sensor's own end point: the wall flag is set and the
actor is not pushed. (Also required, not modelled: the sensor's flags and two bits of core+0x2b8 for the other
side.) `solid_box_side_contact()`; with it 0110820000 went from 12332 to 12339 exact.

## The interface (for the item part and the chamber simulator)

`solid_query(T, top, ntop, box, nbox, side, nside, side_last, ground_last, feet_last, sensors, px, py, x, y, &hit)`:

- In: the fixed tiles (`SolidTiles`, codes per tile); the other actors' shapes **as their owners left them this
  frame** (each owner's update comes earlier in the frame when its profile id is lower, claw.md "Update order"):
  `SolidTop` (one feet-only top: owner position and offset now and at its previous update, the segment, margin,
  kind, id), `SolidBox` (a box now and at its previous registration, id; pass only registered ones), `SolidSide`
  (one vertical face); `side_last[2]` and `ground_last` / `feet_last`: what the actor's right / left sensors and
  feet touched at its last update (ids, -2 "something else", -1 nothing; `ground_last` is an index into `top`);
  the sensors; the place before the update's moves (actor +0x304/+0x308) and after them, **the ride step already
  added** (`solid_top_dx/dy` of the top stood on last update, or the box's step).
- Out (`SolidHit`): the place, flags (ground / on a top / on a box / wall left / wall right / ceiling), which top,
  box or side was hit, and for fixed ground the row and the columns under the feet (for note blocks).
- What the caller does with it, as main+0x1079e20 (bob.h `bob_collide` is the Bob-omb's version): +0x658 bits
  (1 on ground, 0x102 more on another actor's shape, 0x1000 / 0x2000 walls, 0x4000 when vx points into the wall,
  0x3000000 ceiling), +0x668 = vy and vy = 0 on landing, +0x66c = vy and vy = 0 if > 0 at a ceiling, the forced
  flags of +0x524 bits 19 / 20, the note-block calls, the carried speed +0x320 on leaving a moving thing.
- The item's own sensors differ (spring: 8, 5, 9, 12.5, 4); everything else is the same code.

## Gaps

- (2026-11-17) Fixed tiles are the game's static shapes now (solid_static.h); see the top for what is open.
- The ride step of a P-switch that slides differs by a few ulps (bob.md); which copy of the position the game
  uses is not known.
- The P-switch box's registration (when +0x2e0 = 6) is not a rule yet.
- Head hits on boxes and pushed-through hits are read, not checked. Two ceiling hits at y + 15.9 = 1541.03 and
  1447.44 (0000441002, Bob-omb 222 at 2,899 and 224 at 3,515) remain: the game's records are empty afterwards, the
  owner is not known.
- The squeeze search (feet and head both blocked), the push-out and snap-down steps, the riding box variant.
- The squash before the switch: see above; no rule.

## Boxes: the test used for sides and head (2026-11-15; read, checked)

main+0xe32120 sends the side sensors to vtable +0xa8 = main+0xe32260, not +0xa0 (the head goes there too unless
core+0x3af bit 0; for the Bob-omb's head the dumps say +0xa0: with +0xa8 false ceilings and squashes appear, so the
flag is taken as set): the cross range is widened by half the sensor's size (sides (hi - lo) / 2 = 2.5 for a Bob-omb, head the
feet half width 4), and a proper hit accepts a start up to 4 px past the face's previous place (`solid_box_ray2`).
This is what lets a P-switch box riding a carrier push a Bob-omb whose side sensor's middle is just above the box
(0000441002, Bob-omb 224, 4,371..4,380). The feet keep main+0xe321c0 (`solid_box_ray`).
- (SUPERSEDED 2026-11-15, ride round: the step is WITH the ride, see the top) The trailing-sensor contact rule compares the actor's own step **without its ride** with the box's step (so a
  Bob-omb riding a P-switch upwards beside another P-switch's box only touches it; 0110820000, 222, 4,013..4,018).
  solid_query takes the ride from `top[ground_last]`.

## Order of the vertical and side passes (2026-11-15; read at main+0xe19390 0xe1a3f0, checked)

Feet and head are cast at the moved place first; their result only places the side sensors. After the sides the
height goes back to the value before the casts (plus the sides' vertical part, 0 here) and feet and head are cast
again from the final x; the final pass decides the ground and the ceiling (`solid_vert_cast`, called twice;
crusher bits of both passes are kept). This undid a false landing on a P-switch top that the side push moved the
Bob-omb off (0110820000, 224, 4,606).

## acc10 (2026-11-16): no crusher bits from the first vertical pass [G, read]

main+0xe19390 sets core+0x180 bits 0 and 1 before the first vertical pass (feet and head at the moved place, l. 655:
`*(core+0x180) = (.. & ~4) | 3`) and clears bit 0 after it. main+0xe2e770 (and main+0xe2b3c0 for tops), after a box
test that hit, calls main+0xe270b0(shape, core, record, dir): it links the shape's crush node (+0x198) into the core's
crush list (+0x148) only when core+0x180 bit 0 is clear, a global bit (shape +0x2a8 -> +0x90 -> +0x70 bit 0) is clear,
the node is not linked already, and the record is null or has +3 set or the sensor's +0x39c bit 5 is set (+3 is clear
for a "test, record nothing" answer of main+0xe21f70 and for the trailing-sensor contact). main+0xe1cd80 runs the
list's delegates at the end of each sweep with that sweep's dir: main+0xe246d0, the crusher test (`solid_crush_bit`),
which unlinks the node. So **the first vertical pass sets no core+0x324 bit**; `solid_query` clears h->crush after it
(`SOLID_CRUSH_NOFIRST`), and the cast memo keeps each cast's own crush bits (it was keeping the running total, which
the final pass's replay would have or-ed in). 1448002270 (Bob-omb 225 at 3,518: P-switch 166's box rising from under
it was met only by the feet's first cast, `k` 3; the game's +0x324 is 0) exact. The same gate holds the first touch
list (core+0x168, the feet callbacks at the sweep's end): already `SolidHit.ftop` ("not in the first vertical pass").
