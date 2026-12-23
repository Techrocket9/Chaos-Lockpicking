# RRB-LMG-Q4G: spring-timed codes (the bonk map, `spring_code.py`, first natural codes)

2026-12-03, smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). Times are pad-script updates as in the README;
x is Mario's x from the live log (middle of his bottom edge), in tiles. *Seen* = in the run named; *inferred* = not
run.

The maker's code was entered with the star room's springs ("whenever the springs cycle up they bonk Mario's head
against the question block above him"), one block per spring cycle. So a code is a list of standing places, one per
cycle. This note gives the map from where Mario stands to what a pass releases and when, a compiler from such a list
to a pad (`spring_code.py`), and the first natural code run to the third drop.

**In short.**

- **Bonk map (rows 15 and 17 seen, identical; row 19 seen for two springs).** A spring's up-pass lifts Mario iff his
  x is within **13 px** of the spring's centre (column + 0.5); it bumps the block(s) over x - 2 px and x + 2 px, so
  **two blocks iff x is within 2 px of a column boundary**, one block otherwise. Under an even column b there are
  three zones: b + 2..5 px left spring, b + 5..11 px **no spring** (dead), b + 11..14 px right spring. Odd (spring)
  columns release from b + 2..14 px. The down-pass does nothing (no lift, no bump, x unchanged). A bonk does not move
  x. A bonk under a used block lifts Mario the same but bumps nothing (no bump actor, no star).
- **Release times** (star appears; mod 256, cycle k adds 256): row 17 = spring's bottom turn + 44, row 15 = + 19,
  row 19 = + 65; per spring in the table below.
- **S1** (row 18 left to right with (218, 18) at the automatic first bonk, then row 16 left to right, then the waiting
  spot) **ran exactly as intended** in `sc_S1`: 32 releases, each the one intended at the predicted update, all 32 in
  the pen at 12,233 with 32 distinct phases. **No kill at drops 1 to 3** (target Goombas at offsets 27, 31, -12; a kill
  needs 14..16). Run time 130 to 144 s wall clock for a run to 13,400 (with the seesaw dump).
- **Unexpected: the donut (233, 14) in row 15's floor.** Standing on it at all (any part of Mario's feet) drops it 47
  updates later; it is back 120 updates after it is gone. Walking onto its hole kills Mario (S1's first two runs,
  `sc_S1_donut` and `sc_S1_hole`, died at ~10,050 and ~10,240). So (233, 16) and (234, 16) need care; the compiler
  handles it (stand with one foot on the solid neighbour, step off after the bonk, wait for the donut). The same
  mistake in the compiler's walk to the waiting spot killed `sc_S2` (fixed afterwards and checked in a probe).
- **S2b** (S2 from the fixed compiler: the spring columns only, 219..233 in row 18 and then in row 16, stepping away
  from the automatic first bonk; run by the coordinating session afterwards, `sc_S2b`) **ran as intended too**: 14
  releases, 14 stars in the pen at 12,233, 14 distinct phases. **No kill at drops 1 to 3** (offsets -31, 33, 51).

## The bonk map

Measured by placing Mario at chosen x in rows 17 and 15, one test per spring cycle, each test under a fresh block
where the block was the question (probes `sc_pA`, `sc_pB`, `sc_pC`, `sc_pD`, `sc_pE` in row 17; `sc_p15A`, `sc_p15C`,
`sc_p15E` in row 15; `sc_p19` in row 19). x below is the logged x at the bonk.

**Reach (lift or not), by distance d = |x - (spring column + 0.5)|** (seen):

| Row | lifted at d | not lifted at d |
|---|---|---|
| 17 | 0.352 .. 0.703, 0.751 (230.251), 0.797 (220.297), 0.805 (228.695), 0.806 (220.306), 0.804 (230.304) | 0.816 (218.684), 0.819 (226.319), 0.826, 0.828, 0.831, 0.832, 0.851, 0.853, 0.889, 0.901, 0.906, 0.938, 0.948, 0.965, 0.966, 1.006 (wall), 1.041 (star_effects) |
| 15 | 0.771 (220.271), 0.785 (218.715), 0.799 (230.299), 0.803 (226.303) | 0.813 (228.687), 0.828 (222.328, 224.672), 0.856, 0.938..0.966 |

So the edge is between 0.806 and 0.813: **d < 13 px (0.8125)**, the same on both sides of a spring and in both rows.
Mario's half-width is 7.9 px, so a spring reaches him only with about 5 px of overlap.

**Blocks bumped, by e = x - n for the nearest column boundary n** (seen):

| Row | two blocks (n - 1 and n) at e | one block at e |
|---|---|---|
| 17 | +0.022 (234.041 is +0.041), +0.091, +0.092, -0.022, -0.081, -0.103, -0.115 | +0.131, +0.156, +0.162, +0.194, +0.229, -0.148, -0.159 |
| 15 | +0.054, +0.114, -0.071, -0.120 | +0.155, -0.154, +0.19 |
| 19 | +0.022 | (221.282: one) |

So **two blocks iff |e| < 2 px (0.125)**; the single block is the one under Mario's middle.

**The map as zones** (offset from the block column's left edge b; rows 15, 17, and 19 as far as seen):

| Column | Zone (px from b) | Spring | Released |
|---|---|---|---|
| any | -2 .. +2 | the spring reaching him | b - 1 and b (if both are blocks) |
| odd b (219..225, 229..233) | 2 .. 14 | b (under him) | b |
| even b, between springs b - 1 and b + 1 | 2 .. 5 | left, b - 1 | b |
| | 5 .. 11 | none | nothing |
| | 11 .. 14 | right, b + 1 | b |
| 218 | 11 .. 14 (Mario lands at 12.75) | 219 | 218 |
| 226 | 2 .. 5 | 225 | 226 |
| 228 | 11 .. 14 | 229 | 228 |
| 234 | 2 .. 5 (the wall of row 17 is at 8.1) | 233 | 234 |
| 227 (donut column) | 226.31 .. 228.69 | none | nothing |

The compiler stands at the zone middles: odd b + 8 px, even b + 3.5 px (left spring) or b + 12.5 px (right spring),
218 at the landing x 218.797. Each zone of an even column is 3 px wide; the walking model hits it to 0.2 px.

**Other facts (seen).**

- The down-pass of every spring in row 17 left Mario alone: in all probes he stood through it and only the up-pass
  lifted him (one lift per cycle), and his x at the next bonk was the planned x to 0.01 px. In row 15 the two passes
  are one event (the spring turns at y 14, its top at Mario's feet): one lift, at the bottom turn + 3.
- A bonk does not move x (every lift in the logs keeps x to the bit).
- Under a used block: lifted the same (0.78 tile in row 17), no profile-42 bump actor, no star (`sc_pE` at 2,527;
  `sc_p19` at 2,799). The lift is the same with a fresh block, so a used block does not change Mario's motion.
- The lift: row 17 Mario rises from the bottom turn + 25 to y + 0.78 and is back on the floor 14 updates later; row 15
  from + 3, up 0.72; row 19 from + 46, up 0.75.
- Donuts in the floor: (233, 14) and (227, 14) under row 15, (217, 16) and (227, 16) under row 17. Standing on (233, 14)
  (`sc_pDon`): first contact 2,777, it falls at 2,824 (47 later), gone at 2,840, back at 2,960 (120 later), and does not
  drop again under a Mario already standing there. Mario partly on it and partly on the neighbour is held by the
  neighbour. Walking across a donut (226 -> 228 in rows 15 and 17) is too short to drop it under him.

## Release times

Bottom turns (y 14) of the seven springs, first after the start (+ 256 k): 219: 1,734; 221: 1,729; 223: 1,723;
225: 1,718; 229: 1,707; 231: 1,702; 233: 1,697 (from the README's top turns - 128; checked: every bonk of every probe
and run came at the predicted update). Star appearance (profile 244) = bump (profile 42) + 14.

| | 219 | 221 | 223 | 225 | 229 | 231 | 233 | after bottom turn | |
|---|---|---|---|---|---|---|---|---|---|
| row 15: star mod 256 | 217 | 212 | 206 | 201 | 190 | 185 | 180 | lift + 3, bump + 5, star + 19 | seen (all seven) |
| row 17: star mod 256 | 242 | 237 | 231 | 226 | 215 | 210 | 205 | lift + 25, bump + 30, star + 44 | seen (all seven) |
| row 19: star mod 256 | 7 | 2 | 252 | 247 | 236 | 231 | 226 | lift + 46, bump + 51, star + 65 | seen for 219, 221 |
| rows 21, 23, 25 | | | | | | | | star about + 86, + 108, + 129 | inferred (+ 21.33 a row: the spring's 2 tiles at 1.5 px) |

Example: (218, 18) at the first bonk appears at 2,034 (= 1,734 + 256 + 44), (234, 16) in cycle 34 at 10,676.

So within a cycle the release time is fixed by row and spring; the left spring of an even column releases 5 or 6
(11 between 225 and 229) updates later than the right one. A natural code's pen phases follow from the cycle and the
journey: S1's phases come in two interleaved runs moving +18 every second cycle (256 a cycle against the pen's 462,
less 16 a tile of journey within a row half).

## The compiler: `spring_code.py`

```
.venv/bin/python -I levels/RRB-LMG-Q4G/spring_code.py plan S1               # the plan, no file
.venv/bin/python -I levels/RRB-LMG-Q4G/spring_code.py build S1 S1           # writes levels/RRB-LMG-Q4G/code_S1.pad
.venv/bin/python -I levels/RRB-LMG-Q4G/spring_code.py build p "17:x=219.06 17:x=220.94" --probe --out <dir>
.venv/bin/python -I levels/RRB-LMG-Q4G/spring_code.py check sc_S1           # every star against the code
```

**Code format** (also in the script's header): entries `<row>:<col>[:L|:R][@<cycle>]` (stand in gap row 15 or 17
under block (col, row + 1); L/R the spring under an even column), `<row>:x=<x>` (probes), `wall` (row 17 -> row 15
by the many_stars route: to the wall, LEFT 260 from 2,284 + 256 k, at rest at 217.004 398 later), `drop` (row 17's
left part -> row 15 over the donut (217, 16)), `spot` (to the waiting spot), `wait=<n>`. Cycle k is the pass whose
spring at 219.5 bottoms out at 1,990 + 256 k; without `@` an entry takes the first cycle it can reach. The code is
written into the pad's first line as a comment, which `check` reads back from the run's `input.pad`.

What it does:
- **Walking** (seen, exact to 0.01 px in every probe): from rest, holding a direction adds 0.1 px an update to the
  speed below 0.6 px, then 0.03 px, to 1.5 px; released, the speed falls by 0.05 px an update. A button at pad
  position i shows in the log's x at i + 2. A move is a few taps from rest (greedy, to 0.2 px). Mario is still
  sliding at 1,975; the first press may come at 1,976.
- **Timing**: a walk runs only while no spring that could reach any point of it is in Mario's row (after that
  spring's up-pass of the previous cycle plus 15, before its down-pass), so Mario is in place for both passes. If a
  walk does not fit one quiet window, it stops in a dead zone on the way (220.5, 222.5, 224.5, 226.45, 228.5, 230.5,
  232.5) and goes on next cycle.
- **First bonk**: if the code does not start with `17:218@0`, Mario first steps 6 updates left (218.459, out of
  reach), else (218, 18) is released at 2,034 (seen in `sc_S2`, built before this rule).
- **Donuts**: a standing place over (233, 14) is taken at 233.30 (one foot on (232, 14)); after its bonk Mario steps
  back to 232.30 before any walk that would cross the donut, and the walk waits until it is back (lift + 210). Standing
  at 234.21 for (234, 16) the donut drops under his left foot, which is harmless; he then walks right, away from it.
- `check`: stars (block, update, pen entry, phase = entry mod 462, in the pen at 12,233, collected or lost), bump
  actors when the log has them, every lift of Mario, and per code entry: the expected block(s) and star update
  against what came, flagging MISS, DOUBLE, WRONG BLOCK, TIME, and releases not in the code.

**Upper rows (not in the compiler).** Rows 19..25 need a climb (the vines at x 217 and at x 226..228; `more_stars.md`,
`star_power.md`) and a way down (walk off the row's left end, fall down column 216 to row 15) or out (the vines at the
top right, not worked out). The map should be the same (seen for row 19: the lift time is row 17's + 21, doubles as in
rows 15 and 17). The compiler's timing rule does not carry over: it wants Mario in place from a spring's down-pass to
its up-pass, and in gap row r those are 2 (r - 14) / 0.09375 updates apart (64 in row 17, 192 in row 23; the spring is
below the row in between), which from row 23 up leaves no time to walk. Only the up-pass matters (the down-pass did
nothing wherever it was seen), so the rule for the upper rows is: not within reach of a spring during its up-pass
through his row, unless meant. Climbs also have to be timed so that Mario touches no star on its way up the donut
columns (`more_stars.md`). Rows 15 and 17 give 32 blocks, 14 with the spring columns only (15 with the automatic
first); the 32 to 50 stars bracketed in `more_stars.md` need the upper rows if a code uses the spring columns only.

## The runs

| Run | Pad | To | What |
|---|---|---|---|
| `sc_pA` | `extracted/.../scratch_spring/code_pA.pad` | 3,648 | row 17: two-block boundary at the spring columns' left edges (the first move started 2 updates early: positions 0.04 off plan, logged x used) |
| `sc_pB` | `code_pB.pad` | 3,904 | row 17: the same at even boundaries (spring left of Mario's middle) |
| `sc_p15A` | `code_p15A.pad` | 3,904 | row 15: two-block boundaries; the donut (233, 14) drops and comes back |
| `sc_pC`, `sc_p15C` | `code_pC.pad`, `code_p15C.pad` | 3,904, 4,139 | rows 17, 15: half-width overlaps (d 0.94..0.97): never lifted |
| `sc_pD` | `code_pD.pad` | 3,904 | row 17: d 0.75..0.91 |
| `sc_pE`, `sc_p15E` | `code_pE.pad`, `code_p15E.pad` | 4,160, 4,139 | rows 17, 15: d 0.77..0.86; a bonk under a used block |
| `sc_p19` | `p19.pad` (`mk19.py`) | 2,900 | row 19 via the vine at 217: lift at 2,292, (218, 20) and (219, 20) at 2,311, (221, 20) at 2,562 |
| `sc_pDon` | `code_pDon.pad` | 3,900 | row 15: 232, 233, 234 and the waiting spot with the donut handling |
| `sc_pSpot` | `code_pSpot.pad` | 3,238 | row 15: 233 then the waiting spot (the fix after `sc_S2`): on the spot at 3,100 |
| `sc_S1_donut` | (old builder) | 13,400 | S1, (233, 16) from x 233.49: on the donut alone, fell in at ~10,005, died; 30 of 32 released as intended |
| `sc_S1_hole` | (old builder) | 13,400 | S1, (233, 16) from 233.30: released, then walked into the donut's hole at ~10,190, died |
| `sc_S1` | `levels/RRB-LMG-Q4G/code_S1.pad` | 13,400 | **S1 as intended** (below) |
| `sc_S2` | `levels/RRB-LMG-Q4G/code_S2.pad` | 13,400 | S2 (odd columns only, rows 18 then 16): all 14 intended releases at the intended updates, plus (218, 18) at the automatic first bonk; Mario fell into the donut hole on the way to the waiting spot (~6,390) and died: no cell, no drops |
| `sc_S2b` | `levels/RRB-LMG-Q4G/code_S2b.pad` | 13,400 | S2 from the fixed compiler: 14 releases as intended (0 entries not as intended), all 14 in the pen (phases 4, 169, 172, 194, 196, 206, 223, 231, 412, 415, 425, 437, 442, 450; last entry 7,102), Mario in the cell; drops 1 to 3 at offsets -31, 33, 51: no kill |

Probes: `extracted/levels/RRB-LMG-Q4G/scratch_spring/probe.sh <name> <pad>` (all actors in the live log from 1,900).
Long runs: `scratch_spring/full.sh <name> <pad>`, the command of `more_stars.md` with the pad ending at 13,400
(`LOCK_LIVE_IDS=95,47,162,244`, `LOCK_DIE_OUT`, the seesaw dump from 12,200; screenshots 3,000, 10,700, 12,300).

## S1 in detail (`sc_S1`)

Code: `17:218@0 17:219 .. 17:226 17:228 .. 17:234 wall 15:218 .. 15:226 15:228 .. 15:234 spot`: one block per cycle,
cycles 0..15 in row 17, leave the wall at 6,124, at rest in row 15 at 6,522, cycles 18..32 and 34 in row 15 (one cycle
skipped for the donut), on the waiting spot by ~11,000, in the cell at 12,300.

Every release is the intended block, alone, at the predicted update (`check`: 0 entries not as intended, no other
release). Star, update, pen entry, phase:

(218,18) 2034 2507 197; (219,18) 2290 2747 437; (220,18) 2546 2987 215; (221,18) 2797 3222 450; (222,18) 3053 3462 228;
(223,18) 3303 3696 0; (224,18) 3559 3936 240; (225,18) 3810 4171 13; (226,18) 4066 4411 253; (228,18) 4311 5211 129;
(229,18) 4567 5436 354; (230,18) 4823 5691 147; (231,18) 5074 5917 373; (232,18) 5330 6157 151; (233,18) 5581 6401 395;
(234,18) 5837 6632 164; (218,16) 6617 7121 191; (219,16) 6873 7361 431; (220,16) 7129 7601 209; (221,16) 7380 7836 444;
(222,16) 7636 8076 222; (223,16) 7886 8310 456; (224,16) 8142 8550 234; (225,16) 8393 8785 7; (226,16) 8649 9025 247;
(228,16) 8894 9752 50; (229,16) 9150 9992 290; (230,16) 9406 10232 68; (231,16) 9657 10467 303; (232,16) 9913 10707 81;
(233,16) 10164 10942 316; (234,16) 10676 11438 350.

32 stars in the pen at 12,233, 32 distinct phases, largest gap between neighbouring phases 48 (much more even than the
jump-made inputs, whose rows arrive as lumps). Drops (`star_effects.passings`): drop 1 (icicle leaves 12,796) Goomba 1
at offset 27, drop 2 (13,049) Goomba 3 at 31, drop 3 (13,361) Goomba 5 at -12: **no kill** (8 Goombas fired by 13,400).
`star_effects.py kills` agrees.

## Not done

- Rows 21..25 and the spring at x 235.5 (period 170, rows 19..25 only), and codes using them.
- More natural codes run to the drops: only S1 and S2b so far; other orders (right to left, row 16 first) need a
  row 15 -> 17 climb that the compiler does not have.
- The entry: all of this is for the walking entry (Mario at rest at x 218.797 in row 17 from 1,976). Running through
  the corridor (RIGHT + Y held) lands him in row 19 at 1,760 instead (`sc_corr_run`; README, "A run, in order").
- The exact head-check and reach rule in the code (the numbers are fitted to the probes at 0.1..0.2 px resolution:
  2 px and 13 px are the round values that fit).
- What killed Mario in the donut's hole 50 updates after he fell in (both times).
