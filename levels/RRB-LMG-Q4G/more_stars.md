# RRB-LMG-Q4G: more than 32 stars (50, 67 and 100)

2026-12-03, smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). Two questions, answered by one set of runs:

1. Does the output machine change regime with more stars (the left arm on the slope or at the +45 clamp, braked, so
   that one-star differences stay small)?
2. Do the Goomba statistics move away from the lock's 60 stored times beyond 32 stars (which would bracket the
   maker's input at about 32)?

Everything here is *seen* in the runs named unless marked *inferred*. Tables from `more_stars.py` (route, twin,
regime, goombas), `many_stars.py` (seesaw, table), `lift_pattern.py` (fit, corr, period) and `star_effects.py`
(kills); commands at the end.

**In short.**

- **All six rows can be reached.** Mario climbs the vine at x 217 from gap row 15 straight up through the donuts of
  column 217 to any gap row up to 25 and jumps off into it; after a row he walks off its left end, falls down column
  216 to row 15 and climbs again. Inputs of **50** (rows 16, 18, 20), **67** (also row 22, one block missed) and
  **100** stars (all six rows, four blocks unhit) were made, every star in the pen at 12,233 and alive to the end.
- **Regime: the left arm goes down, but the seesaw is not held, and the chaos is the same.** The mean angle goes
  -1 (32 stars), +6 (50), +10 (67), +19 (100) degrees; with 100 stars the left arm is above +20 degrees on 54 to 57%
  of updates. But in the four new runs it is at rest on no update after the first 37 (`ms32`: seven spells, the
  longest those 37), at +45 on at most 0.1%, and keeps
  swinging (sd 13 to 14 degrees). The clean one-star twin with 100 stars separates as fast as any pair before: 1
  degree 224 updates after the first difference, 10 degrees after 296; mean |difference| 12 to 14 degrees from 13,000
  on; 2 of 123 Goombas identical, 0 of 60 drops with the same offset.
- **The Goomba statistics move away from the lock's beyond 32 stars.** The targets' correlation with the required
  times is +0.69 for `ms32`, +0.58 (50), +0.29 (67), -0.16 and -0.21 (100); the lift's 426-update component keeps
  its size to 67 stars but its phase moves (-59, -36, +3 degrees; required -60) and it is gone at 100; the targets'
  mean time grows (182, 194, 196, 202; required 186). 50 stars is still close to the lock (lag-1 -0.34, amplitude and
  share explained of the lift sine as required); 67 and 100 are not. *Inferred*: the maker's input had roughly 32 to
  50 stars; more than about 60 is unlikely.
- **Unexpected**: with 100 stars (both twins) one extra Goomba is fired, at 12,325, 24 updates after the first; the
  rest of the firing schedule is unchanged. The tables below drop it (`more_stars.py goombas`); `many_stars.py
  goombas` and `lift_pattern.py` count it, which shifts the odd/even targets by one for those two runs.

## How the inputs were made (`more_stars.py pads`)

The route (all *seen* in the probes and the full runs; pad-script positions, a button reaching the game one update
later):

- **R17**: the 32-star pads' first part unchanged (`many_stars.build` defaults, t17 2,210, dep 2,284): row 18's 16
  stars, then Mario walks left off row 17 to row 15 and rests at x 217.004.
- **Climb**: UP at x 217.0 in row 15 grabs the vine at x 217 (x snaps to 217.125); Mario climbs 1 px an update up
  through the donuts of column 217 (none blocks him; seen up to row 25 in `mp_A`, from row 17) and RIGHT + A at y
  about (row - 0.3) jumps him off into the gap row; RIGHT 30 and he rests near x 218.5. UP for 60, 92, 124, 156
  updates reaches rows 19, 21, 23, 25.
- **Upper sweep** (rows 19, 21, 23): from 2,790, 3,790, 4,790: thirteen jumps every 9 updates (left half), 18
  updates of RIGHT past x 226..228 without jumping, ten more jumps (right half), on to the wall (x 236.506) and a
  standing jump under (236, r). Which blocks a sweep hits depends on the springs it meets (a jump can hit nothing, or
  a block already hit), so each was checked in a probe: rows 20 and 24 gave all 18, row 22 gave 17 ((226, 22) missed).
- **Down**: from the wall, LEFT for 300 updates: Mario walks off the row's left end at x ~217.5 (the donut
  (217, r - 1) under him drops), falls straight down column 216 (x 216.500) to row 15 (y 15.5, against the wall at
  x 216.5); RIGHT 8 and he rests at x 217.004 again. Seen from rows 19, 21, 23 and 25.
- **Row 25** (row 26's blocks): climb at 6,036, sweep from 6,240 with five jumps after x 227: they hit (229..234, 26)
  ((228, 26) missed), 15 stars; then LEFT down to row 15 at ~6,650, before the first star of row 26 comes down the
  shaft (~6,880). Row 26's stars rise above the top row and travel on top of it (y 27..29.5), right to x 236 and back
  left, then over x 217 and down the shaft.
- **R15**: the 32-star pads' row-15 part, started at 2,682 + k * 256 (the same spring phase as `stars32c.pad`; at
  another phase, `mp_100a`, a jump landed on the vine at x 227 and Mario stuck there): (218..226, 16) and
  (228..233, 16), then the standing jump under (234, 16) at t15 = start + 1,080, when every other star is in the
  pen, then right to the waiting spot (235.5, 14).
- **Timing the climbs**: every star of a row's blocks rises into the gap row above, slides right to the donut column
  at x 227 (the right half's to x 236.5 first and back), goes up that column to row 25, slides along row 25 (right to
  236 and back, depending on its direction) to x 217, hops over (y up to 27.5) and falls diagonally down the shaft
  (x 216.7 -> 212.9) into the pen (`ms32c` star 128; `mp_B`). So all stars use row 25 and column 227, never column
  217 below row 25. Each climb is timed after the row it enters is empty (seen: row 21 empty 180 updates after row
  20's last release), and the climb to row 25 600+ updates after row 24's last release. The falls down column 216 from
  rows 19 to 23 are safe at any time (*inferred* from the stars' path: in column 216 a star is only above y 26).
- **Never jump at x 227 in row 25**: it reveals the hidden block (227, 26) and kills the coin blaster on top (seen in
  `mp_A`: jump at 2,210, the blaster (serial 112) knocked off and gone by 2,366). In every full run here the blaster
  is alive.

| Pad | Run | Stars at 12,233 | Rows (stars) | Releases | Last pen entry | R15 start, t15 |
|---|---|---|---|---|---|---|
| `stars50.pad` | `ms50` | 50 | 18 (16), 20 (18), 16 (16) | 2,007..4,547 | 5,309 | 3,450, 4,530 |
| `stars67.pad` | `ms67` | 67 | + 22 (17) | 2,007..5,571 | 6,333 | 4,474, 5,554 |
| `stars100.pad` | `ms100` | 100 | + 24 (18), 26 (15) | 2,007..8,131 | 8,893 | 7,034, 8,114 |
| `stars100_twin.pad` | `ms100_twin` | 100 | the same, (234, 16) 256 later | 2,007..8,387 | 9,149 | 7,034, 8,370 |

Star counts are from the live logs (`more_stars.py route`): every star seen at 12,233 is inside the pen's walls (x
212.49..214.51; a few at y 15.543, the top of their bounce, just above `many_stars.py`'s box limit of 15.54, which is
why its `stars` command marks one to three per run "NOT IN PEN"), and every one is alive until the course restarts at
30,525: none was collected or lost. Pen phases: 48 distinct of 50, 65 of 67, 92 of 100 (largest gap between
neighbouring phases 161, 72, 90 of 462). Mario in his cell at 12,300, 20,000 and 30,000 in all four (log;
screenshots 12,300 of `ms100`); 60 drops in each.

**The 100-star limit.** The video says the game holds at most 100 stars. It was not tested: the most-star input has
exactly 100 (four blocks, (226, 22), (228, 26), (235, 26), (236, 26), left unhit by the sweeps' misses), and the
100th star ((234, 16), the last release) appeared normally. What happens at a 101st release is not known.

## The probes

| Run | To | What it established |
|---|---|---|
| `mp_A` | 2,517 | UP from 1,940 (Mario just landed in row 17 at x 216.8) climbs the vine at x 217 through the donuts (217, 18..24) to row 25 at 1 px an update; jump-off into row 25; jumps along row 25 hit (218..226, 26); column 227 is open in every gap row (the blaster stands on top, at (227, 26)); a jump at x 227.27 revealed the hidden block and killed the blaster; row 26's stars travel on top of the top row. |
| `mp_B` | 3,950 | the R17 part, the climb from row 15 to row 19 (UP 60), a row-20 sweep (17 of 18: (235, 20) missed with nine right-half jumps, so ten are used), the walk left from the wall (232 updates to x 217.5) and the fall down column 216 to (216.5, 15.5); star paths and when each gap row empties. Donuts (profile 37 while shaking) drop about 20 updates after Mario stands on them. |
| `mp_100a` | 8,221 | first full route with climbs from row r to r + 2 by a timed walk left: failed at row 21 (springs slowed the walk, he reached x 217.4 late and stayed in row 21), and the row-15 sweep at another spring phase stuck Mario on the vine at x 227. Row 22 gave 18 there. |
| `mp_100b` | 8,435 | the final route (down to row 15 and climb again each time): 100 stars, all in the pen by 8,038 except (234, 16) (8,893 in `ms100`); Mario at the waiting spot from ~8,180. Its pad is `stars100.pad` cut at 8,300. |

## The seesaw, from 12,234 to 30,525 (the regime question)

`more_stars.py regime` and `many_stars.py seesaw`. "Rest" is speed exactly 0; the four new runs have one spell of
37 updates right at the release (12,234..12,270) and none after; `ms32` has that one and six short ones.

| Run | Stars | Mean | sd | Range | Rest | At +45 (longest) | > +20 (spells, longest) | Landings on the arm | ground y 2.0..2.5 | y 5.0 (lift) |
|---|---|---|---|---|---|---|---|---|---|---|
| `ms32` | 32 | -0.8 | 9.2 | -45.0..+34.6 | 0.34% | 0 | 1.2% (3, 124) | 82.9% | 0.8% | 15.8% |
| `ms50` | 50 | +6.3 | 16.0 | -40.2..+39.9 | 0.20% | 0 | 24.2% (50, 408) | 74.2% | 7.2% (2.0) | 14.2% |
| `ms67` | 67 | +10.4 | 15.9 | -31.7..+45.0 | 0.20% | 0.01% (1) | 32.0% (59, 254) | 65.7% | 13.3% (2.0) | 14.3% |
| `ms100` | 100 | +19.3 | 13.4 | -23.6..+45.0 | 0.20% | 0.06% (1) | 57.0% (80, 337) | 49.7% | 25.1% (2.0) | 11.8% |
| `ms100_twin` | 100 | +19.2 | 14.1 | -21.6..+45.0 | 0.20% | 0.10% (1) | 53.8% (82, 305) | 50.9% | 24.2% (2.0) | 11.7% |

Histogram, share of updates in 10-degree bins from -45 (-45..-35, .., +35..+45):

| Run | | | | | | | | | |
|---|---|---|---|---|---|---|---|---|---|
| `ms32` | 0.003 | 0.011 | 0.052 | 0.195 | 0.522 | 0.180 | 0.030 | 0.009 | 0.000 |
| `ms50` | 0.008 | 0.040 | 0.057 | 0.097 | 0.264 | 0.181 | 0.247 | 0.097 | 0.009 |
| `ms67` | 0.000 | 0.011 | 0.062 | 0.112 | 0.194 | 0.172 | 0.243 | 0.164 | 0.041 |
| `ms100` | 0.000 | 0.000 | 0.010 | 0.045 | 0.129 | 0.125 | 0.291 | 0.303 | 0.097 |
| `ms100_twin` | 0.000 | 0.000 | 0.012 | 0.048 | 0.134 | 0.158 | 0.254 | 0.265 | 0.130 |

- **The extrapolation holds for the mean, not for "held".** The left arm is down (above +20 degrees) most of the
  time with 100 stars, but in 80 separate spells, the longest 337 updates; it touches +45 on 11 to 18 updates; it
  never rests. *Inferred*: the arm lies near the slope (+26.6 degrees) and is knocked off it again and again by the
  Goombas on the right arm and the star landings; the brake on the slope does not hold it.
- **Where stars land changes.** With the left arm down, a quarter of all landings (100 stars) are on the ground at y
  2.0..2.5 under the arm's end instead of on the arm (32 stars: 1%), and only half are on the arm. Each star still
  lands about every 43 updates (420 to 424 landings per star).

## How the 100-star twins separate

`more_stars.py twin ms100 ms100_twin`: 99 of 100 stars have the same release, pen entry, and position and velocity at
12,233 to the bit; the only difference is (234, 16) (released 8,131 / 8,387, pen 8,893 / 9,149). So it is a clean
one-star twin (+256 in release and in pen entry: pen phase 115 against 371).

`many_stars.py pair` and `table` (the new last line of the table):

| Pair | Stars | > 0 | > 0.1 | > 1 | > 10 | 12.0-12.5k | 12.5-13k | 13-14k | 14-16k | 16-20k | 20-30.5k | equal stretches | identical G | same drops | kills |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `ms32c` / `ms32c_late` (for comparison) | 32 | 12,283 | 12,349 | 12,469 | 12,665 | 0.26 | 2.4 | 5.4 | 10.2 | 8.4 | 5.8 | 1/8 0/32 2/81 | 2/122 | 1/60 | 3 8 |
| `ms100` / `ms100_twin`: (234, 16) +256 | 100 | 12,302 | 12,313 | 12,526 | 12,598 | 0.05 | 5.9 | 14.4 | 12.5 | 8.8 | 10.2 | 1/8 2/32 4/82 | 2/123 | 0/60 | 3 3 |

- First difference to 1 degree: 224 updates (32 stars: 186), to 10 degrees: 296 (32 stars: 382). Mean |difference|
  per 500 updates: 5.9 at 12,500, then 7 to 17 to the end, never back near zero (3.0 at 30,000 and 0.2 at 30,500
  only because the course restarts). Angles bit-identical on 0.6% of updates.
- Stretch differences per Goomba from the first ones: +11, +5, -7, 0, +16, ...; 1 of the first 8 equal, 2 of 123
  Goombas identical, no drop with the same target offset. As chaotic as with 1 to 32 stars: **no tame regime at 100
  stars.**

## The Goombas against the lock

`more_stars.py goombas` (the regular 122 Goombas; `ms100`'s extra one dropped; the same numbers as `many_stars.py
goombas` and `lift_pattern.py fit/corr` for the runs without an extra Goomba). "Targets" are the odd Goombas;
"stretch" x 219 -> 225 as in `many_stars.md`; the lift fit and the correlation use `lift_pattern.py`'s stretch (x 219
-> 227 less 53).

| Run | Stars | G0 | G1 | Targets mean | sd | lag-1 | dev mean | dev sd | 225->227 = 53 | Kills | Lift sine: mean, amplitude, phase, explains (2 harm.) | Corr. with required, sd of diff. |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| required | | | 178 | 186.0 | 15.6 | -0.36 | | | | 60 | 185.9, 13.9, -60, 0.40 (0.57) | |
| `cell1` | 0 | 222 | 235 | 189.2 | 10.4 | +0.26 | +3.1 | 18.4 | 97% | 1 | 189.3, 0.5, -50, 0.00 (0.00) | +0.02, 18.6 |
| `ms32` | 32 | 182 | 178 | 181.9 | 17.7 | -0.40 | -4.2 | 13.5 | 55% | 6 | 181.2, 16.6, -59, 0.40 (0.57) | +0.69, 13.7 |
| `ms32c` | 32 | 182 | 191 | 183.6 | 17.1 | -0.37 | -2.5 | 17.9 | 52% | 3 | 183.6, 13.8, -81, 0.28 (0.33) | +0.45, 18.0 |
| `ms50` | 50 | 198 | 166 | 193.8 | 19.8 | -0.34 | +7.7 | 19.0 | 27% | 5 | 189.8, 17.9, -36, 0.38 (0.65) | +0.58, 17.2 |
| `ms67` | 67 | 191 | 165 | 195.5 | 15.3 | -0.09 | +9.5 | 21.4 | 21% | 4 | 190.8, 14.3, +3, 0.38 (0.49) | +0.29, 19.2 |
| `ms100` | 100 | 188 | 197 | 201.7 | 17.4 | -0.22 | +15.7 | 24.2 | 12% | 3 | 196.7, 13.7, +26, 0.22 (0.41) | +0.11, 24.7 |
| `ms100_twin` | 100 | 177 | 204 | 200.7 | 21.7 | -0.23 | +14.7 | 25.8 | 17% | 3 | 194.3, 9.1, +10, 0.08 (0.35) | +0.26, 23.6 |

`lift_pattern.py fit/corr` on all Goombas (so for the 100-star runs the targets are shifted by one after Goomba 1):
`ms100` amplitude 4.3 at +128 degrees, explains 0.03; `ms100_twin` 11.2 at +104, 0.11; correlations -0.16 and
-0.21. `lift_pattern.py period`, all Goombas with odd and even means removed: `ms32` 427 (0.42), `ms50` 428 (0.41),
`ms67` 425.5 (0.30), `ms100` 213 (0.17) then 465.5 and 428 (0.12), `ms100_twin` 213.5 (0.23), 461 (0.23), 427.5
(0.10). So the lift's period is as strong at 50 stars as at 32, weaker at 67, and no longer the main period at 100
(half of it, 213, is: *inferred*, the lift's two passes per period now matter separately).

- **Kills (`star_effects.py kills`, from the live log)**: `ms50` 5 (drops 14, 29, 39, 40, 59; all offset 14), `ms67`
  4 (drops 17, 28, 38 at offset 16, 47), `ms100` 3 (drops 27, 50, 51 at offsets 14, 15, 16), `ms100_twin` 3 (drops
  26, 32, 54). 15 in 240 drops, 1 in 16, as with 16 to 32 stars (1 in 15). None at drop 1 (the 32-star runs killed
  there twice).
- **The other stages loosen further**: x 225 -> 227 takes 53 for 55% of Goombas with 32 stars, 27% with 50, 21% with
  67, 12 to 17% with 100; fired -> 219 is 23 for 93% with 32 stars but only 27% with 100 (mostly 24 or 25). *Inferred*:
  with the left arm down the right arm is up, so a Goomba meets the arm differently from the note block on.
- **What it says about the maker's input (*inferred*)**: the stored times match the 32-star runs best (correlation
  +0.69 and +0.45, the lift sine's phase within 21 degrees), 50 stars nearly as well (+0.58; phase 24 degrees off; lag-1
  and amplitude as required, but the mean 8 too long and Goomba 1 at 166 against 178), 67 stars clearly less (+0.29,
  phase 63 degrees off, lag-1 near 0) and 100 not at all. So the maker's input is bracketed: roughly 32 to 50 stars,
  likely under about 60. One run per count beyond 32 (two at 100), all with the stars in a few clusters of phases, so
  the boundary is rough.

## The extra Goomba at 100 stars

In `ms100` and `ms100_twin` a Goomba appears at (217.0, 4.375) at 12,325, 24 updates after the first (12,301); the
third and every later one come at the usual times (12,515, 12,635, ...). Not in `ms50`, `ms67` or any earlier run.
Mario's fall and landing are the same as in `ms32` update for update (12,232..12,328), so it is not the camera effect
of `star_power.md` (`sp_right2`). It adds a load on the seesaw early on, and it shifts every "odd Goomba" count in
scripts that number Goombas by firing order.

**Found on 2026-12-04: the roof's coin blaster was dead.** These two runs' pad knocked it off on the way through
row 25 (their death log, `runs/ms100/die.txt`, has serial 112, profile 62, at update 6,351; not noticed when they
were made, and it is why all 100 of their stars reached the pen: the right half of the roof was open). Every run
without the roof blaster has this Goomba, at any star count (220 of 220 trials from the blaster-off base, 28 to 38
stars). It is Goomba blaster 98's first try, which is refused while the roof blaster lives (the README, "The output
machine"; what refuses it is not found). The inference that was here before (the left arm touching the blasters'
track column) is wrong.

## What was not done

- Inputs between 50 and 67, or other 100-star inputs; only one input per count (two runs at 100), all with stars in
  a few phase clusters (rows' left halves arrive as lumps, `many_stars.md`).
- A twin at 50 or 67 stars; differences of more than one star.
- More than 100 stars (the limit is the video's statement, not tested).
- Killing the coin blaster at the top on purpose (a jump at x 227 in row 25). `ms100` and `ms100_twin` did it without
  meaning to (above); the others keep it. Done since in `warp_codes.md` and the README (2026-12-04).
- Why (226, 22) and (228, 26) were missed in the final route ((226, 22) was hit in `mp_100a`, whose climb to row 21
  came from row 19, so the sweep started from a slightly different state; row 26 was not reached there); not needed
  for the counts.
- `many_stars.py`'s `PAIRS` got one line (the 100-star twin) so that `table` prints it; its other output is unchanged.
- The cause of the extra Goomba.

## Runs and commands

Full runs (31,500 updates, as in `many_stars.md`: `LOCK_LIVE_OUT` from 1,900 with ids 95, 47, 162, 244,
`LOCK_DIE_OUT`, the seesaw dump, screenshots 3,000, 12,300, 20,000, 31,000): `ms50`, `ms67`, `ms100`, `ms100_twin`
(the folder of `ms67` was first named `ms68` and renamed; its `input.pad` equals `stars67.pad`). Probes (all actors
in the live log from 1,900): `mp_A`, `mp_B`, `mp_100a`, `mp_100b`. Scratch pads and the run scripts (`probe.sh`,
`full.sh`) are in `extracted/levels/RRB-LMG-Q4G/scratch_more/`.

```bash
M=levels/RRB-LMG-Q4G/more_stars.py; S=levels/RRB-LMG-Q4G/many_stars.py; L=levels/RRB-LMG-Q4G/lift_pattern.py
R=extracted/levels/RRB-LMG-Q4G/runs
.venv/bin/python -I $M pads
.venv/bin/python -I $M route ms100 500
.venv/bin/python -I $M twin ms100 ms100_twin
.venv/bin/python -I $M regime ms32 ms50 ms67 ms100 ms100_twin
.venv/bin/python -I $M goombas cell1 ms32 ms32c ms50 ms67 ms100 ms100_twin
.venv/bin/python -I $S seesaw $R/ms50 $R/ms67 $R/ms100 $R/ms100_twin
.venv/bin/python -I $S pair $R/ms100 $R/ms100_twin
.venv/bin/python -I $S table
.venv/bin/python -I $L fit ms32 ms50 ms67 ms100 ms100_twin cell1      # also corr, period
.venv/bin/python -I levels/RRB-LMG-Q4G/star_effects.py kills $R/ms50 $R/ms67 $R/ms100 $R/ms100_twin
```

A full run: `TITLE_MOD=$PWD/extracted/levels/RRB-LMG-Q4G/title_mod LOCK_HIDE_TITLE=1 TRACE_LEN=0x240 SETTLE=1
LOCK_LIVE_OUT=$PWD/$R/<run>/live.bin LOCK_LIVE_FROM=1900 LOCK_LIVE_IDS=95,47,162,244 LOCK_DIE_OUT=$PWD/$R/<run>/die.txt
LOCK_MEM_OUT=$PWD/$R/<run>/mem.bin LOCK_MEM_IDS=24 LOCK_MEM_LEN=0x850 LOCK_MEM_FROM=12200 LOCK_MEM_LIST=24:6f0 sh
recomp/run_course.sh $R/<run> levels/RRB-LMG-Q4G/<pad> 3000,12300,20000,31000`.
