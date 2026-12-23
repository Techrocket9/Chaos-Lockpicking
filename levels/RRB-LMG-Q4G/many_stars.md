# RRB-LMG-Q4G: the output machine with many stars

2026-12-02, smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). The question: everything before (`star_effects.md`)
used 0 to 3 stars; the maker's input almost certainly used dozens. Does the output machine behave differently then:
is the seesaw held, or do one-star differences grow slowly or die out? Everything here is *seen* in runs unless marked
*inferred*. Tables from `many_stars.py` (commands at the end).

**In short.**

- **Mario can release a block by jumping.** In a gap row (one tile high) a jump of small Mario hits the ?-block over
  his head; the springs are not needed. Walking right and jumping every 9 updates empties a whole row in about 200
  updates. That gave inputs of **16 stars** (all of row 18, from gap row 17, released 2,007..2,227) and **32 stars**
  (rows 18 and 16; row 16 from gap row 15, 2,723..2,949), all in the pen by 3,711 (4,797 in the latest variant).
  Higher rows need climbing, which was not tried.
- **Not tamer where it matters.** One-star differences separate as fast as with 1 to 3 stars or faster: 1 degree
  157 to 235 updates after the first difference (few stars: 254 to 359), 10 degrees after 189 to 382 (few stars: 484
  to 734). The mean |angle difference| saturates at 4 to 12 degrees within 1,000 updates and stays there to the end;
  it never comes back to zero (angles bit-identical on 0.5 to 1.6% of updates). Of 122 Goombas only 2 to 7 are
  identical between the two runs of a pair, and of the 60 drops 1 to 6 have the same offset.
- **The seesaw is not held.** With many stars it swings around level instead of right-arm-down: mean angle -16 to
  -11 degrees with 1 to 3 stars, about -5 with 16, about 0 with 32; sd 10 to 13 against 8 to 11. At rest 0.2 to
  0.9% of updates (as before), never at either limit. 82 to 86% of star landings are on the arm with any number of
  stars; most of the rest (14 to 16% with many stars, 9 to 11% with few) are on something at y 5.0 under the left
  arm, not the ground (0.1 to 1%).
- **But the Goomba statistics move towards the lock's.** With 32 stars the targets' stretch times have lag-1
  correlation -0.24 to -0.40 (required -0.36; few-star runs +0.17 to +0.46), sd 15 to 18 (required 15.6; few stars
  10 to 14), Goomba 1 takes 178 to 191 (required 178; few stars 233 to 238) and Goomba 0 181 to 182 (few stars 216 to
  222). Two of the four 32-star runs killed at drop 1. Kills: 28 in 420 drops of seven many-star runs (1 in 15), against
  13 in 420 with few stars (1 in 32). *Inferred*: the maker's input had many stars, likely more than 16; the regime is
  right, the chaos is the same.

## How the inputs were made

Probes (`runs/ms_*`, short) showed that a jump in gap row 17 hits the block above: Mario at rest at x 218.8, A at
1,990, star of (218, 18) appears at 2,007 (17 updates after the press). Jumping while walking right does not slow him
(1.5 px an update). A jump grabs a vine if he overlaps one: the vine at x 227 in rows 15 and 17 has to be passed
without jumping (a jump at x 227.0 left him on the vine). A jump near a tile seam can hit two blocks ((228, 18)
and (229, 18) together, Mario at x ~229.1).

The pads are built by `many_stars.py pads` (`build()` documents every step). The route:

1. Mario lands in row 17 and rests at x 218.8 (~1,980). From 1,990: (A + RIGHT for 1, RIGHT for 8) thirteen times
   hits (218..226, 18); 18 updates of RIGHT pass the vine at x 227; six more jumps hit (228..233, 18); he walks on to
   the wall at x 234.506 and a standing jump at `t17` hits (234, 18).
2. He leaves the wall at `dep` (2,284 + a multiple of 256, the same spring phase as the walk of `star_effects.md`),
   walks left off x 217.6 down to row 15 (at x 217.0 from ~2,580) and waits until `dep` + 398.
3. 16 stars: straight right to the waiting spot (235.5, 14), as in the earlier pads, there by ~2,900. No spring
   released a block on the way (checked: exactly 16 stars).
4. 32 stars: the same jumps along row 15 hit (218..226, 16) and (228..233, 16); after the last one he lets go, slides
   to x 234.835, and a standing jump at `t15` hits (234, 16); then right to the waiting spot.

**A bump moves stars passing over the bumped block.** The first versions of the late variants were not one-star
differences: in `stars16` the wall jump at 2,210 bumped the star of (233, 18), which was passing over (234, 18), so
delaying that jump by 256 changed two stars ((233, 18) journey 715 against 829); in `stars32` the jump at 2,932 under
(234, 16) changed the pen entries of all six stars of (228..233, 16) (they reach the pen together at 3,651..3,658
when bumped, spread over 3,658..3,695 when not). Clean pairs were made by jumping when no star is near: `t17` = 2,466
and 2,722, `t15` = 3,762 and 4,018 (after every other star is in the pen). Each pair was checked from the logs: the
state at 12,233 (position and velocity, every bit) is identical for every star but the one changed.

| Pad | Run | Stars | Note |
|---|---|---|---|
| `stars16.pad` | `ms16` | 16 | t17 2,210 (bumps (233, 18)), dep 2,284 |
| `stars16_late234.pad` | `ms16_late` | 16 | t17 2,466, dep 2,540 |
| `stars16_late234b.pad` | `ms16_late234b` | 16 | t17 2,722, dep 2,796: against `ms16_late`, only (234, 18), 256 later |
| `stars32.pad` | `ms32` | 32 | t15 2,932 (bumps (228..233, 16)) |
| `stars32_no222.pad` | `ms32_no222` | 31 | `stars32` without the jump under (222, 16) |
| `stars32c.pad` | `ms32c` | 32 | t15 3,762 |
| `stars32c_late234.pad` | `ms32c_late` | 32 | t15 4,018: against `ms32c`, only (234, 16), 256 later |

All seven are full length (31,500 updates; about 4.8 minutes each), made as in `star_effects.md`, with screenshots
at 3,000, 12,300, 20,000 and 31,000. Every one had Mario in his cell, 122 Goombas and 60 drops, every star in the
pen at 12,233 and none collected or lost before the course restarts at 30,526.

## The input map

`many_stars.py stars` (pen entry = first update in x 212.49..214.51, y 13.0..15.54; phase = entry mod 462):

| Blocks | Release | Journey | Pen entries | Phases |
|---|---|---|---|---|
| (218..226, 18) | 2,007..2,115 | 473 - 16 (x - 218): 473, 457, .., 345 | 2,460..2,480 | 150..170 |
| (228..232, 18) | 2,142..2,178 | 891, 884, 868, 852, 836 | 3,014..3,033 | 242..261 |
| (233, 18) | 2,187 | 715 (bumped at 2,210), 829 (not bumped) | 2,902 or 3,016 | 130 or 244 |
| (234, 18) | 2,227 / 2,483 / 2,739 | 795, 795, 795 | 3,022 / 3,278 / 3,534 | 250 / 44 / 300 |
| (218..226, 16) | 2,723..2,813 | 504 - 16 (x - 218): 504, 488, .., 376 | 3,187..3,227 | 415..455 |
| (228..233, 16) | 2,827..2,880 | 826..777 (bumped); 867..778 (not) | 3,651..3,658 (bumped); 3,658..3,695 | 417..461 |
| (234, 16) | 2,949 / 3,779 / 4,035 | 762, 771, 762 | 3,711 / 4,550 / 4,797 | 15 / 392 / 177 |

- **The journey is a function of the block, nearly.** On the left half (x 218..226) it is exactly 16 updates less
  per tile to the right (the star moves 1 px an update towards the donut column at x 217), whatever the release
  time, so all nine stars of a row reach the pen within 20 updates of each other: **the stars of one row's left half
  arrive almost as one lump** (phases 150..170 for row 18, 415..455 for row 16). On the right half the journey also
  falls by 16 per tile, but with steps of about 9: (230, 18) and (231, 18) took 868 and 852 here, 859 and 843 when
  released at 2,258 (`star_effects.md`); (234, 16) took 762 at 2,949 and 4,035 but 771 at 3,779, although 3,779 and
  4,035 have the same spring phase (mod 256). *Inferred*: something with another period (the spring at x 235.5 has
  period 170; donuts) adds 9 now and then. Not mapped further.
- The 32-star input has 29 to 31 distinct phases, in two clusters of about 40 updates and a few strays (largest gap
  between neighbouring phases 131 to 154 of 462). An input with stars spread more evenly in phase was not built.

## The seesaw, from 12,234 to 30,525

`many_stars.py seesaw`. Shares of updates; landings are a star's vy turning from < 0 to >= 0, "on the arm" when the
star is on the seesaw's rider list that update or the one before or after.

| Run | Stars | Angle mean | sd | Range | At rest | At +-45 | > +20 | Landings | On the arm | At y 5.0 | Ground (y 2.0) |
|---|---|---|---|---|---|---|---|---|---|---|---|
| `f218` | 1 | -16.1 | 13.3 | -45.0..+33.9 | 0.8% | 0 (*) | 1.0% | 428 | 85.7% | 8.9% | 4.4% |
| `f219` | 1 | -15.4 | 12.9 | -45.0..+34.1 | 0.9% | 0 | 1.0% | 428 | 89.3% | 9.6% | 1.2% |
| `f218_219` | 2 | -15.1 | 13.0 | -45.0..+33.7 | 0.7% | 0 | 1.0% | 856 | 86.7% | 10.0% | 2.8% |
| `f230_231` | 2 | -13.3 | 11.6 | -45.0..+33.7 | 0.8% | 0 | 1.0% | 855 | 88.7% | 9.9% | 1.3% |
| `f219_230_231` | 3 | -11.1 | 10.1 | -45.0..+34.4 | 0.7% | 0 | 1.0% | 1,280 | 88.8% | 11.0% | 0.2% |
| `ms16` | 16 | -4.6 | 8.3 | -45.0..+34.2 | 0.9% | 0 | 1.4% | 6,797 | 83.4% | 15.5% | 0.8% |
| `ms16_late` | 16 | -5.0 | 9.5 | -45.0..+34.5 | 0.6% | 0 | 1.0% | 6,798 | 85.6% | 14.0% | 0.1% |
| `ms16_late234b` | 16 | -4.6 | 10.1 | -45.0..+34.2 | 0.6% | 0 | 1.2% | 6,798 | 83.5% | 15.2% | 0.8% |
| `ms32_no222` | 31 | -0.7 | 9.6 | -36.1..+38.6 | 0.4% | 0 | 1.8% | 13,210 | 82.5% | 16.0% | 0.8% |
| `ms32` | 32 | -0.8 | 9.2 | -45.0..+34.6 | 0.3% | 0 | 1.2% | 13,624 | 82.9% | 15.8% | 0.8% |
| `ms32c` | 32 | +0.1 | 10.7 | -45.0..+34.9 | 0.2% | 0 | 3.3% | 13,606 | 81.6% | 16.4% | 1.0% |
| `ms32c_late` | 32 | -0.4 | 8.6 | -29.4..+35.1 | 0.4% | 0 | 1.5% | 13,626 | 83.0% | 16.3% | 0.2% |

(*) 0.0% when rounded: the -45 clamp is touched on a few updates in most runs.

Histogram (share of updates in 10-degree bins from -45): `f218` 0.09 0.21 0.18 0.27 0.23 0.01 0.00 0.01 0;
`ms16` 0.01 0.01 0.08 0.36 0.47 0.06 0.01 0.01 0; `ms32` 0.00 0.01 0.05 0.20 0.52 0.18 0.03 0.01 0.

- **The arm's balance point moves to level as stars are added** (the stars sit on the left arm, the Goombas walk
  the right one), and its swing narrows a little. sd of the angle in 2,000-update windows: few stars 8 to 14, 16 and
  32 stars mostly 5 to 9 (the first 2,000 updates after the release 12 to 15 in all runs).
- **It is not held.** The left arm down (> +20 degrees, the arm on the slope) is 1 to 3% of updates in every run; at
  rest (speed exactly 0) under 1%, and less with 32 stars (0.2 to 0.4%) than with few (0.7 to 0.9%).
- **Where stars land.** Most landings are on the arm with any number. The others are mostly at y 4.997 exactly,
  at star x 212.5..214.0, while the left arm is down (seen at angles +14 to +30): something flat at y 5.0 under the
  left arm. *Inferred*: the lift at x 209..212, y 4..5 and the Goomba blasters' track column at x 214..215 (the course
  has a lift (id 11) at (210.5, 4.5), width 3, and Goomba blasters stacked at x 214.5). Landings on the ground (y 2.0)
  are rare. A star that lands there or on the lift does not push the arm on that landing.
- Each star lands about every 43 updates (425 to 428 landings per star in 18,292 updates) in every run.

## The Goombas

`many_stars.py goombas`. "Stretch" is x 219 -> 225 (`stages.py`); "targets" the odd Goombas; "dev" the targets'
stretch minus the required one (`stages.required`, offset 15).

| Run | Stars | G0 | G1 | Targets mean | sd | lag-1 | dev mean | dev sd | 225->227 = 53 | Kills |
|---|---|---|---|---|---|---|---|---|---|---|
| required | | | 178 | 186.0 | 15.6 | -0.36 | | | | 60 |
| `cell1` | 0 | 222 | 235 | 189.2 | 10.4 | +0.26 | +3.1 | 18.4 | 97% | 1 |
| `f218` | 1 | 220 | 238 | 189.1 | 10.0 | +0.17 | +3.1 | 19.7 | 97% | 4 |
| `f219` | 1 | 220 | 237 | 184.8 | 11.6 | +0.32 | -1.2 | 20.7 | 100% | 1 |
| `f218_219` | 2 | 218 | 238 | 187.6 | 10.9 | +0.46 | +1.6 | 20.1 | 99% | 3 |
| `f230_231` | 2 | 218 | 237 | 181.6 | 13.8 | +0.39 | -4.4 | 21.8 | 98% | 4 |
| `f219_230_231` | 3 | 216 | 233 | 175.3 | 13.4 | +0.23 | -10.7 | 20.2 | 98% | 0 |
| `ms16` | 16 | 202 | 241 | 175.8 | 14.4 | -0.20 | -10.2 | 19.5 | 82% | 4 |
| `ms16_late` | 16 | 207 | 211 | 179.6 | 14.4 | -0.10 | -6.5 | 20.0 | 82% | 1 |
| `ms16_late234b` | 16 | 203 | 241 | 179.5 | 17.5 | +0.09 | -6.6 | 24.9 | 74% | 4 |
| `ms32_no222` | 31 | 182 | 178 | 180.9 | 16.9 | -0.32 | -5.1 | 16.3 | 51% | 2 |
| `ms32` | 32 | 182 | 178 | 181.9 | 17.7 | -0.40 | -4.2 | 13.5 | 55% | 6 |
| `ms32c` | 32 | 182 | 191 | 183.6 | 17.1 | -0.37 | -2.5 | 17.9 | 52% | 3 |
| `ms32c_late` | 32 | 181 | 182 | 180.2 | 15.1 | -0.24 | -5.8 | 15.3 | 52% | 8 |

- **The 32-star runs look like the lock's own numbers** in every statistic that differed before: the sign and size
  of the lag-1 correlation, the spread, Goomba 1's time (178 in two runs: both killed at drop 1) and Goomba 0's
  (182; the lock does not say what Goomba 0 took, but 216 to 222 was what every few-star run had). The 16-star runs
  are in between. This is the strongest evidence so far that the maker used many stars (*inferred*; the lock's
  statistics are 60 numbers, one run each here).
- **The other stages are less fixed with many stars.** fired -> 219 stays 23 (88 to 96%; a few 24); 227 -> 232.5
  stays 42 (100%); but **225 -> 227 is 53 for only about half the Goombas with 32 stars** (48 to 62; 97 to 100% with
  few stars). *Inferred*: with the arm near level a Goomba is still on (or bumped by) the arm past x 225. So with many
  stars "a kill = the target takes T_i over x 219 -> 225" is only approximate; the right statement is the stretch
  219 -> 227 (or straight to 232.5), whose required values are T_i + 53. The kills listed come from the live log, not
  from this approximation.
- Goombas also turn round on the arm now and then (`ms16_late234b`'s Goomba 2 walked back from x 223.8 and took 331
  updates over the stretch), which is where the longest stretches come from.
- **Kills: 28 in 420 drops** of the seven many-star runs (1 in 15; 4, 1, 4, 2, 6, 3, 8 per run) against 13 in 420 of
  the seven few-star runs (1 in 32). All at offsets 14 and 15 (`star_effects.md`'s window), all of target (odd)
  Goombas.

## How fast two inputs separate

`many_stars.py table` (and `pair` for the details). The angle columns are the first update with |A - B| above 0,
0.1, 1 and 10 degrees; then mean |A - B| over windows; then how many stretch times are equal (Goombas 0..7, 8..39,
40..121), how many Goombas are identical (same updates at x 219, 225, 227, 232.5), how many drops have the same
offset of their target, and the kills of A and B.

| Pair | Stars | > 0 | > 0.1 | > 1 | > 10 | 12.0-12.5k | 12.5-13k | 13-14k | 14-16k | 16-20k | 20-30.5k | equal stretches | identical G | same drops | kills |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `f218` / `f219`: a vs b (16 apart in phase) | 1 / 1 | 12,282 | 12,297 | 12,641 | 13,016 | 0.10 | 2.7 | 9.1 | 4.3 | 3.7 | 8.9 | 1/8 4/32 10/81 | 16 | 6 | 4 1 |
| `f218_219` / `f218`: b left out | 2 / 1 | 12,282 | 12,297 | 12,540 | 12,906 | 0.14 | 3.1 | 9.2 | 3.9 | 2.4 | 9.5 | 1/8 3/32 4/81 | 9 | 4 | 3 4 |
| `f218_219` / `f219`: a left out | 2 / 1 | 12,299 | 12,316 | 12,553 | 12,903 | 0.17 | 4.5 | 7.6 | 2.2 | 2.8 | 6.5 | 0/8 5/32 8/81 | 13 | 8 | 3 1 |
| `f219_230_231` / `f230_231`: b left out | 3 / 2 | 12,282 | 12,296 | 12,544 | 12,766 | 0.23 | 5.5 | 7.0 | 8.2 | 4.5 | 11.8 | 0/8 2/32 2/81 | 5 | 1 | 0 4 |
| `ms16_late` / `ms16_late234b`: (234, 18) 256 later | 16 | 12,271 | 12,328 | 12,428 | 12,460 | 3.2 | 29.0 | 12.2 | 9.3 | 4.0 | 6.2 | 0/8 3/32 5/81 | 7 | 6 | 1 4 |
| `ms16` / `ms16_late`: (233, 18) and (234, 18) moved | 16 | 12,271 | 12,327 | 12,428 | 12,460 | 3.2 | 23.9 | 8.1 | 10.9 | 4.2 | 5.3 | 0/8 0/32 5/81 | 6 | 3 | 4 1 |
| `ms32c` / `ms32c_late`: (234, 16) 256 later | 32 | 12,283 | 12,349 | 12,469 | 12,665 | 0.26 | 2.4 | 5.4 | 10.2 | 8.4 | 5.8 | 1/8 0/32 2/81 | 2 | 1 | 3 8 |
| `ms32` / `ms32_no222`: (222, 16) left out | 32 / 31 | 12,491 | 12,502 | 12,659 | 12,870 | 0.00 | 4.7 | 4.4 | 8.9 | 9.4 | 4.6 | 2/8 0/32 6/81 | 4 | 3 | 6 2 |

Time from the first difference to 1 and to 10 degrees: few stars 254..359 and 484..734 updates; 16 stars 157 and
189; 32 stars 186 and 382 (phase moved), 168 and 379 (left out).

- **The many-star regime separates at least as fast.** The 16-star pair is the fastest seen (10 degrees 189 updates
  after the first difference; the first target's stretch 30 updates apart, Goomba 2's 145). The 32-star pairs are
  like the fastest few-star pair. For comparison the angle's own sd is 8 to 11 degrees, so from about 13,000 on the
  two runs of every pair are as far apart as unrelated runs, in every star count.
- **Nothing comes back together.** The mean |A - B| per 500 updates (`pair`) stays between about 1.5 and 20 to the
  end in every pair; it dips to 1.4 to 3 for a window now and then and goes up again. Bit-identical angles on 0.5%
  (32 stars, phase moved), 0.6% (16) and 1.6% (32 vs 31) of the updates, as with few stars (0.4 to 0.7%).
- **Early on a star can be invisible for a while.** Leaving out (222, 16) changed nothing until 12,491, 250 updates
  after the release, and Goombas 0 and 1 kept their times (182 and 178; both runs killed at drop 1). Its landings in
  12,234..12,490 either fell on the lift or added a kick that did not change the acceleration (the minimum
  acceleration +-0.0015 by sign alone, `seesaw.md`). In the other pairs the angles differ from the first landing
  (12,271..12,283). So the first target is sometimes untouched by a one-star change and sometimes moved by 1 to 30
  updates: 16 stars -30; 32 stars +9 and 0; few stars +1, 0, +1, -4 (and +3 for {a,c,d} against {b,c,d},
  `star_effects.md`).
- Goomba stretches equal between the two runs: 0 to 2 of the first 8, 0 to 3 of Goombas 8..39 with many stars,
  against 0 to 1 and 2 to 5 with few. Identical Goombas 2 to 7 of 122 (few stars 5 to 16). Drops with the same
  target offset 1 to 6 of 60 (few stars 1 to 8).

## Checks against artefacts

- Every many-star run: 122 Goombas fired, 60 drops (icicles leaving y 12), Mario in the cell (screenshots at 12,300
  and 20,000; the HUD's kill count agrees with the log, e.g. `ms16` 1/60 at 20,000 after its kill at drop 21).
- Star counts: every star seen at 12,233 in the pen, and alive to 30,525 (when the course restarts); no star limit
  reached (32 of the 100 allowed). Each star lands about 425 times after 12,234, so none is stuck or gone.
- The seesaw dumps reach 30,525 in every run.

## What was not done

- More than 32 stars: rows 20..26 (and the extra blocks at x 235..236) need a way up, not worked out (the vines in
  the gap rows reach only the block above; the brick at (227, 18) and the donuts close the columns). The maker
  probably used more; the trend from 16 to 32 (mean angle -5 to 0, lag-1 correlation to -0.3) suggests the lock's
  statistics are already in reach at 32, but how 50 or 100 stars behave is not measured.
- An input with phases spread evenly: these inputs have two clusters of about 40 updates in phase (a row's left half
  arrives in the pen as one lump). Releases spread over many spring cycles were not tried.
- Only one clean pair per size (two for 32 counting the left-out star), one phase change each (+256 updates in
  release; +256 and +247 in pen entry). Two-star or larger differences between many-star inputs were not tried.
- The off-arm surface at y 5.0 is inferred from the course objects, not checked in a dump. The rule that makes a
  journey 9 longer now and then is not found.

## Commands

```bash
M=levels/RRB-LMG-Q4G/many_stars.py; R=extracted/levels/RRB-LMG-Q4G/runs
.venv/bin/python -I $M pads
.venv/bin/python -I $M stars $R/ms16 $R/ms16_late $R/ms16_late234b $R/ms32 $R/ms32c $R/ms32c_late $R/ms32_no222
.venv/bin/python -I $M seesaw $R/f218 $R/f219 $R/f218_219 $R/f230_231 $R/f219_230_231 $R/ms16 $R/ms32
.venv/bin/python -I $M goombas $R/cell1 $R/f218 $R/ms16 $R/ms32 $R/ms32c $R/ms32c_late $R/ms32_no222
.venv/bin/python -I $M pair $R/ms32c $R/ms32c_late
.venv/bin/python -I $M table
```

A full run as made here: the command of `star_effects.md` with the pad from this folder and screenshots
`3000,12300,20000,31000`.
