# RRB-LMG-Q4G: what stars do, measured in the game

2026-12-02, smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). Three questions from the owner before any
simulator: (A) do the effects of two star sets add, (B) how fast two inputs that differ in one star separate, (C) one
real kill, to pin the kill's timing. Everything here is *seen* in runs unless marked *inferred*. The tables come from
`star_effects.py` (commands at the end).

**In short.**

- **A: no.** The seesaw's angle is additive to within 1% only from the first star landing (12,281) to about 12,340.
  It stops when the first discrete event (the Dry Bones leaving the arm, a landing, a brake) falls on a different
  update in the four runs; by 12,360 the residual is as large as the effects. The stretch times are not additive
  even for the first Goombas: residuals 0..+1 for Goomba 0, -2..-6 for Goomba 1, up to 19 for Goomba 2, tens from
  Goomba 4 on, in three triples.
- **B: fast, but not instantly to chaos.** One star 16 updates apart in pen phase: the angle differs by 0.1 degree
  from 12,297, 1 degree from 12,641, 10 degrees from 13,016. The first Goomba's stretch is equal, the second's 1
  update off, the third's 9; from Goomba 4 on the stretch times are as different as unrelated runs, with stretches
  where they come back together for a while.
- **C: kills happen, and the old death log missed them.** An icicle kill does not go through the enemy death hook
  (`LOCK_DIE_OUT` stays empty): the Goomba gets a defeated hop and falls through the floor. 13 kills in 7 runs
  (420 drops), one of them in the old reference run `cell1` (the README said 0). **Offsets 14 and 15 killed every
  time (11 of 11), 16 in 2 of 5 cases, 13 and 17 never (5 and 7 cases).** So a kill needs the target Goomba at
  x 232.5 14 or 15 updates after the icicle leaves, a window of two updates (plus part of a third), not 20 as
  assumed before.

## The inputs

Stars (all *seen* in each run's live log; "at 12,233" is position in tiles and velocity in px per update). A star's
state at 12,233 was the same in every run that has it, to the last bit of the logged floats, so X+Y has the same
stars with the same phases as X and Y.

| Star | Block | Released | Pen entry (journey) | Phase mod 462 | At 12,233 |
|---|---|---|---|---|---|
| a | (218, 18) | 2,034 | 2,507 (473) | 197 | (213.8062, 15.2695) v (+1, +1.375) |
| b | (219, 18) | 2,034 | 2,491 (457) | 181 | (214.2563, 15.0508) v (-1, -1.625) |
| c | (231, 18) | 2,258 | 3,101 (843) | 329 | (213.8062, 14.5781) v (+1, +2.5) |
| d | (230, 18) | 2,258 | 3,117 (859) | 345 | (212.8062, 14.5273) v (+1, -2.375) |

How they were had (all in gap row 17, where Mario lands at x 218.8 at ~1,972; positions from the live log's player
position, which reads 0.57 more than the README's 218.23):

- **a**: standing still, the spring at x 219.5 bonks him into (218, 18) at 2,034 (as in `three_stars.pad`).
- **b**: 8 updates of RIGHT at 1,976 put him at 219.195; the same spring then bonks only (219, 18). With 5 updates
  (219.031) it releases both (218, 18) and (219, 18).
- **no a**: 6 updates of LEFT at 1,976 put him at 218.459, clear of the spring: nothing at 2,034 or later.
- **c and d**: walking RIGHT along row 17 so as to be at about 230.8 at 2,238 (start 2,092 from 218.459, 2,100 from
  219.195, 2,096 from 218.797): the spring at x 231.5 bonks both.
- **The way to the waiting spot** is the same in all: drop to row 15 at x 217.6 and walk right. Row 15 has springs
  too: a walk that passed x 234 at ~2,484 released (233, 16) and (234, 16), one that passed x 219.1 at 2,240 released
  (219, 16) and (220, 16). Starting RIGHT at 2,200 from x ~217.1 got through clean (at the spot by ~2,410).

## The runs

All full length (31,500 updates), with `LOCK_LIVE_OUT` from 1,900 thinned to profiles 95, 47, 162, 244,
`LOCK_DIE_OUT`, and a dump of the seesaw from 12,200 (`LOCK_MEM_IDS=24 LOCK_MEM_LEN=0x850 LOCK_MEM_LIST=24:6f0`).
Mario reached the waiting spot in all of them. 0x850 holds the angle, speed, acceleration and torque sum but not the
top speed at +0x8e0, so `seesaw.py` does not open these dumps; `star_effects.py` reads the angle itself. The thinned
live log has no switch hits (profile 15), so `timeline.py` lists none for these runs; and its "deaths" come from
die.txt, which misses icicle kills (C).

| Run | Pad | Stars | Kills |
|---|---|---|---|
| `cell1` (old; seesaw dump `mem0`, to 13,952) | `wait.pad` | none | 1 |
| `stars3` (old; dump `mem3`, to 13,952) | `three_stars.pad` | a c d | 0 |
| `f218` | `star218.pad` | a | 4 |
| `f230_231` | `stars230_231.pad` | c d | 4 |
| `f219` | `star219.pad` | b | 1 |
| `f219_230_231` | `stars219_230_231.pad` | b c d | 0 |
| `f218_219` | `stars218_219.pad` | a b | 3 |

Each run took about 4.7 minutes. 5 full runs and 10 probes to ~3,500 were used.

## A. Do star effects add?

Three triples, each against the zero-star run: X = {a}, Y = {c, d}, X+Y = `stars3`; X = {b}, Y = {c, d},
X+Y = `f219_230_231`; X = {a}, Y = {b}, X+Y = `f218_219`. dX is the X run's angle minus the zero run's, the residual
is dXY - dX - dY. Mean absolute values per window, in degrees (angles to 13,952, where the zero and three-star dumps
end):

| Window | {a}+{c,d}: mean \|dXY\| | mean \|res\| | {b}+{c,d}: mean \|dXY\| | mean \|res\| | {a}+{b}: mean \|dXY\| | mean \|res\| |
|---|---|---|---|---|---|---|
| 12,280..12,299 | 0.017 | 0.00005 | 0.046 | 0.0070 | 0.056 | 0.00006 |
| 12,300..12,319 | 0.057 | 0.0004 | 0.180 | 0.0068 | 0.256 | 0.0027 |
| 12,320..12,339 | 0.256 | 0.0007 | 0.415 | 0.0056 | 0.522 | 0.0044 |
| 12,340..12,359 | 0.379 | 0.123 | 0.596 | 0.129 | 0.568 | 0.031 |
| 12,360..12,379 | 0.132 | 0.798 | 0.129 | 0.805 | 0.542 | 0.037 |
| 12,400..12,419 | 0.341 | 0.812 | 0.183 | 0.827 | 0.809 | 0.134 |
| 12,440..12,499 (arm at rest) | 0.04..0.07 | 0.170 | 0.003..0.03 | 0.104 | 0.12 | 0.051 |
| 12,540..12,559 | 3.12 | 0.171 | 3.65 | 0.128 | 2.34 | 0.029 |
| 12,580..12,599 | 7.59 | 0.339 | 8.37 | 0.352 | 5.23 | 0.294 |
| 12,600..12,699 | 3.24 | 0.75 | 3.39 | 2.06 | 2.10 | 1.04 |
| 12,700..12,799 | 6.59 | 8.55 | 5.67 | 5.49 | 2.18 | 3.25 |
| 12,900..12,999 | 18.6 | 17.5 | 18.4 | 20.0 | 2.07 | 19.6 |

- **The angle adds only at the start.** Up to 12,339 the residual is under 0.0013 degree in the first triple and
  under 0.011 in the others (under 1% of the effect, except the first 20 updates of {b}+{c,d}). In the first two
  triples it jumps at 12,351..12,352 and from 12,360 is as large as the effects; in {a}+{b} it stays at 2% to 17%
  of the effect until 12,600 and then grows the same way. From 12,700 the residual is as large as the differences
  themselves in all three.
- **Why** (from the dumps, with `seesaw.md`'s law): the arm's motion is a chain of regime changes, each on one
  update. In the zero run the Dry Bones leaves the rider list at 12,352; in {a}, {c,d} and {a,c,d} at 12,351. The
  Dry Bones' later touches fall on 12,416/12,429/12,437 (zero), 12,413/12,430 ({a}), 12,412/12,437 ({c,d}),
  12,414/12,430/12,437 ({a,c,d}). Each such shift is an all-or-nothing change to the acceleration (0 against
  0.0015), and which update it lands on is not a sum of the single shifts. Also inside one regime two kicks need not
  add: with the acceleration at its minimum 0.0015 by sign, a second same-sign kick adds nothing unless the torque
  passes 129.6 (in {b}+{c,d} at 12,283..12,284 the combined run moved exactly as {b} alone: the first landing of
  {c,d}, which moved {c,d} alone from 12,283, changed nothing there).
- **The arm at rest keeps a constant residual** (0.170, 0.104, 0.051 degree in 12,440..12,499): where it comes to
  rest on the slope is not additive either.
- **Stretch times** (updates; zero-star value, then dX, dY, dXY, residual):

| Goomba | zero | {a}+{c,d}: dX dY dXY res | {b}+{c,d}: dX dY dXY res | {a}+{b}: dX dY dXY res |
|---|---|---|---|---|
| 0 | 222 | -2 -4 -5, +1 | -2 -4 -6, 0 | -2 -2 -4, 0 |
| 1 | 235 | +3 +2 +1, -4 | +2 +2 -2, -6 | +3 +2 +3, -2 |
| 2 | 167 | -5 -3 +11, +19 | +4 -3 +9, +8 | -5 +4 -3, -2 |
| 3 | 196 | -3 -25 -20, +8 | -7 -25 -16, +16 | -3 -7 -1, +9 |
| 4 | 149 | +25 +36 +18, -43 | +17 +36 +18, -35 | +25 +17 -7, -49 |
| 5 | 224 | -39 -52 -41, +50 | -44 -52 -44, +52 | -39 -44 -4, +79 |
| 6 | 183 | -3 +5 -13, -15 | -13 +5 -9, -1 | -3 -13 +9, +25 |
| 7 | 193 | +4 -31 -20, +7 | -15 -31 -25, +21 | +4 -15 -10, +1 |

  Goomba 0 (on the arm 12,324..12,546) is nearly additive (within 1 update), Goomba 1 within 2 to 6, Goomba 2 only
  in one triple. From Goomba 4 on the residuals are as large as the effects (mean |res| 7 to 39 over 4..15, 6 to 13
  over 16..119). Goomba 1 is the first target (drop 1).
- **What this says for an attack** (*inferred*): a sum-to-target split over stars works for no drop at all, not even
  drop 1, unless one adds a correction of a few updates; the coupling is not a small perturbation but a sequence
  of threshold events. Three triples with stars of two release times are a small sample; the mechanism (regime
  changes on single updates) makes it unlikely that other sets behave much better.

## B. How fast do two inputs separate that differ in one star?

**{a} against {b}** (`f218`, `f219`): one star each, from neighbouring blocks at the same update. Pen entries 2,507
and 2,491, so the phase differs by 16 updates (197 against 181); at 12,233 they are 0.45 tile apart and moving in
opposite directions. b first lands on the arm at 12,281 (the angles differ from 12,282), a at 12,298.

| Window | mean \|angle a - angle b\| | max |
|---|---|---|
| 12,280..12,299 | 0.055 | 0.113 |
| 12,300..12,419 | 0.12..0.21 | 0.22 |
| 12,440..12,499 (at rest) | 0.10 | 0.11 |
| 12,500..12,599 | 0.15..0.77 | 0.80 |
| 12,600..12,699 | 1.8 | 3.9 |
| 12,800..12,999 | 3.8..4.7 | 8.5 |
| 13,000..13,099 | 9.3 | 13.4 |
| 13,200..14,499 | 8..15 | 23 |
| 14,500..16,499 | 0.9..3.6 | 17 |
| 16,500..24,999 | 0.6..7.2 | 24 |
| 25,000..28,999 | 13..24 | 44 |
| 29,000..30,525 | 0.7..1.8 | 5.6 |

First update over 0.1 degree 12,297; over 1 degree 12,641; over 10 degrees 13,016. Stretch times (a, b, a - b):
Goomba 0 220 220 (equal), 1 238 237 (+1), 2 162 171 (-9), 3 193 189 (+4), 4 174 166, 5 185 180, 6 180 170,
7 197 178 (+19), 8 149 170 (-21), 9 224 188 (+36). Equal for 1 of Goombas 0..7, 0 of 8..19, 4 of 20..39, 9 of
40..79, 1 of 80..119; mean |difference| 7, 10, 6, 4, 12. The angles were exactly equal on 50 updates after 12,282
(18,700..19,036 and 23,666..23,667), but the runs did not merge: stretch times differ again after.

**{a, c, d} against {b, c, d}** (`stars3`, `f219_230_231`; the same one-star difference with two more stars):

| Window | mean \|difference\| | max |
|---|---|---|
| 12,280..12,419 | 0.06..0.22 | 0.22 |
| 12,440..12,499 | 0.04 | 0.04 |
| 12,500..12,599 | 0.21..0.78 | 0.80 |
| 12,600..13,599 | 0.36..2.9 | 4.8 |
| 13,600..13,999 | 4.9..7.9 | 13.8 |

Over 1 degree at 12,729, over 10 at 13,647. Stretch times: Goomba 0 +1, 1 +3, 2 +2, 3 -4, 4 0, 5 +3, 6 -4, 7 +5,
8 +8; mean |difference| 2.8 (max 5) for Goombas 0..7, then 13 to 14 for 8..39, 10 to 11 after.

So one star's phase moves the second Goomba (the first target) by 1 to 3 updates and the first eight by a few to 20;
the window of a kill is two updates (C). Two samples; the difference grows by an order of magnitude every 300 to 400
updates in the first 800, and the second pair separated more slowly than the first.

## C. Kills

**What a kill looks like.** On the update of the kill the Goomba's velocity jumps from (0.0312, 0) (its conveyor
state; its position still moves 0.1471 a tile in x and y each update) to (0.0938, +0.2285) tile per update; it then
rises, falls at -0.25 through the cloud, the conveyors and the floor and is gone from the live log about 81 updates
later at y -2.5. Nothing in die.txt: `LOCK_DIE_OUT` hooks the enemy base's death function (main+0x128e8f0), which this
kill does not call (*seen* in all 13). **The kill counts for the clear condition** (*seen*): the counter on screen
reads 0/60 in `cell1`'s screenshot at 13,030 and 1/60 at 20,000, and that run's one kill is at 17,446.

**All 13 kills** (offset = update the Goomba first has x >= 232.5 minus the update the icicle is first below y 12;
the icicle "leaves" 42 updates after the switch hit; Goombas numbered from 0 in firing order):

| Run | Update | Drop | Goomba | Offset | Kill at leave + |
|---|---|---|---|---|---|
| `cell1` | 17,446 | 17 | 33 | 15 | 20 |
| `f218` | 13,680 | 4 | 7 | 14 | 19 |
| `f218` | 14,546 | 7 | 13 | 14 | 19 |
| `f218` | 16,892 | 15 | 29 | 14 | 19 |
| `f218` | 22,448 | 34 | 67 | 16 | 20 |
| `f230_231` | 20,381 | 27 | 53 | 16 | 20 |
| `f230_231` | 22,448 | 34 | 67 | 15 | 20 |
| `f230_231` | 22,719 | 35 | 69 | 15 | 20 |
| `f230_231` | 26,238 | 47 | 93 | 14 | 19 |
| `f219` | 16,892 | 15 | 29 | 14 | 19 |
| `f218_219` | 16,018 | 12 | 23 | 14 | 19 |
| `f218_219` | 16,893 | 15 | 29 | 15 | 20 |
| `f218_219` | 22,447 | 34 | 67 | 14 | 19 |

Every killed Goomba is the target of its drop (an odd one, as the README says). The first one in detail
(`f218`, drop 4; tiles, velocity in tiles per update):

| Update | Goomba | Icicle |
|---|---|---|
| 13,677 | (232.9170, 9.9170) v (0.0312, 0) | (232.5, 11.2828) v (0, -0.0797) |
| 13,678 | (233.0641, 10.0641) v (0.0312, 0) | (232.5, 11.1984) v (0, -0.0844) |
| 13,679 | (233.2112, 10.2112) v (0.0312, 0) | (232.5, 11.1094) v (0, -0.0891) |
| 13,680 | (233.3049, 10.4397) v (0.0938, 0.2285) | (232.5, 11.0156) v (0, -0.0938) |

The other twelve have the same shape: on the kill update the Goomba is at y 10.31 or 10.44..10.46, x 233.18 or
233.30..233.33, and the icicle at 11.0156 (kill at leave + 19) or 10.9172 (leave + 20, the update it lands). All 13
rows are printed by `star_effects.py kills`.

**Offsets over all seven runs** (every Goomba and drop with the Goomba at x 232.5 within -40..60 updates of the
icicle leaving; 420 drops):

| Offset | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 |
|---|---|---|---|---|---|---|---|---|
| passings without a kill | 12 | 5 | 0 | 0 | 3 | 7 | 6 | 13 |
| kills | 0 | 0 | 7 | 4 | 2 | 0 | 0 | 0 |

Every integer offset from -10 to 40 occurred at least once; only 14, 15 and 16 ever killed.

**One offset does not explain everything; one place does.** 14 and 15 kill every time seen (11 of 11), 16 in 2 of 5.
What decides 16 is where the Goomba is within its 0.1471-tile step: with g = the Goomba's x at leave + 19 minus
232.5 (its position at leave + 20 is g + 0.1471 along the diagonal), the five offset-16 passings had g = 0.5829,
0.5814 (killed) and 0.5763, 0.5737, 0.5661 (not). Over all passings at offsets 12..18 (`star_effects.py near`),
taking the Goomba's position of the update before and the icicle's of the update itself (dx = Goomba x - 232.5,
dy = icicle y - Goomba y, feet, tiles), a kill came on the first update with **dx <= 0.732 and dy <= 0.836** (the
largest values among the kills), and no non-kill had any update with both dx < 0.857 and dy < 0.840 (the nearest:
(0.8576, 0.658), (0.8617, 0.748), (0.5763, 0.8408)). So the kill box in that frame has its right edge between 0.732
and 0.857 and its top between 0.836 and 0.841 tile; the top is pinned to 0.08 px. This is a fit to 13 kills and the
non-kills around them, not the game's rule read from the code (which positions the collision test compares is
not known, and the box's left and lower edges were never reached).

**The window** in the Goomba's arrival (g from 0.579 to somewhere in 0.825..1.005): 1.7 to 2.9 updates. Arrival
times seen so far fall on few sub-update positions (g at offsets 14, 15, 16 was 0.805..0.825, 0.727..0.732,
0.566..0.583), so in practice offsets 14 and 15 are kills, 16 sometimes, and 13 (g 1.005..1.022 seen; g down to
0.882 possible) is not excluded for other sub-positions.

**Consequences, corrected in the README and `stages.py`:**

- The required stretch times are for offset 15 (were 20): each is 5 less than before, and one less (offset 14)
  kills too. 8 of the 9 different kills had the stretch the new list asks for or one less; drop 4's Goomba took
  197 against 198 for offset 14 (one of its fixed stages was an update longer), so the stretch alone is off by one
  now and then.
- p per drop: 13 kills in 420 drops, about 1 in 32 (between the video's 1/20 and the README's 1/60). Per run 0 to 4.
- `cell1` had one kill (drop 17), not none. The README's "if timing alone decides, 14 or 21" came from reading
  die.txt; 14 is a kill offset, 21 is not.

## The seesaw seldom rests

From the five new full dumps (the coordinator's check, the same day). The one state in which the seesaw forgets its
own past is at rest (speed exactly 0: level and empty, or braked on the slope at about +26.6 degrees). It is at rest
on about 1% of updates, in 9 to 15 spells a run (median 5 to 13 updates, longest about 80). Two different inputs have
the bit-identical seesaw state (angle and speed) on 0.4 to 0.7% of updates, and after 13,700 on 0.0 to 0.3%, in 0 to
6 spells. So the seesaw's two numbers are not reset often enough to cut the run into independent pieces.

## Not settled

- The kill box's exact edges and which update's positions the game compares (read the icicle's collision, profile
  47, main+0x293bbf0, and the Goomba's damage path); whether part of offset 13 kills.
- Additivity was measured on three triples of one- and two-star sets with two release times; B on two pairs, both
  with a 16-update phase difference. A one-cycle-later release of the same block (phase difference 256 mod 462) and
  sets of many stars were not tried.
- Why the second B pair separated more slowly than the first.

## Commands

```bash
E=levels/RRB-LMG-Q4G/star_effects.py; R=extracted/levels/RRB-LMG-Q4G/runs
.venv/bin/python -I $E stars $R/f218 $R/f219 $R/f230_231 $R/f218_219 $R/f219_230_231 $R/stars3
.venv/bin/python -I $E add $R/cell1,$R/mem0 $R/f218 $R/f230_231 $R/stars3,$R/mem3
.venv/bin/python -I $E add $R/cell1,$R/mem0 $R/f219 $R/f230_231 $R/f219_230_231
.venv/bin/python -I $E add $R/cell1,$R/mem0 $R/f218 $R/f219 $R/f218_219
.venv/bin/python -I $E pair $R/f218 $R/f219
.venv/bin/python -I $E pair $R/stars3,$R/mem3 $R/f219_230_231
.venv/bin/python -I $E kills $R/cell1 $R/stars3 $R/f218 $R/f230_231 $R/f219 $R/f219_230_231 $R/f218_219
.venv/bin/python -I $E near  $R/cell1 $R/stars3 $R/f218 $R/f230_231 $R/f219 $R/f219_230_231 $R/f218_219
```

A full run as made here (pad from this folder):

```bash
R=extracted/levels/RRB-LMG-Q4G/runs/<name>; mkdir -p $R; TITLE_MOD=$PWD/extracted/levels/RRB-LMG-Q4G/title_mod \
  LOCK_HIDE_TITLE=1 TRACE_LEN=0x240 SETTLE=1 LOCK_LIVE_OUT=$PWD/$R/live.bin LOCK_LIVE_FROM=1900 \
  LOCK_LIVE_IDS=95,47,162,244 LOCK_DIE_OUT=$PWD/$R/die.txt LOCK_MEM_OUT=$PWD/$R/mem.bin LOCK_MEM_IDS=24 \
  LOCK_MEM_LEN=0x850 LOCK_MEM_FROM=12200 LOCK_MEM_LIST=24:6f0 sh recomp/run_course.sh $R levels/RRB-LMG-Q4G/<pad> 12300,20000
```
