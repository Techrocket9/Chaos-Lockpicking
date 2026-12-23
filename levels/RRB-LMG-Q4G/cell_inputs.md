# RRB-LMG-Q4G: Mario's inputs in the cell, the random seed, two bypasses

2026-12-03, smm2recomp (v3.0.3, title-screen play). Four questions from the owner: (1) what holding LEFT (and other
inputs) does to each drop, (2) whether the output depends on the random seed, (3) two ways around the lock, (4) what
the stars land on at y 5.0. Everything is *seen* in the runs named unless marked *inferred*. Base input `wait.pad`
(no stars), reference run `cell1`. Tables from `cell_inputs.py` (commands at the end).

**In short.**

- **1: each drop can be had on time or one update late, chosen drop by drop; drop 1 also two late.** LEFT makes
  Mario jitter with period 6 against the left blaster; the drop is on time if the hit falls on one of the six
  phases, one late otherwise. Releasing LEFT gives on time; pressing LEFT so that the hit is not on that phase gives
  one late. Tested on drops 2 to 5 separately. RIGHT, DOWN, LEFT/RIGHT alternating and LEFT pressed after the hit
  change nothing. Nothing gave "one early". At drop 1 a timed jump gives +1 or +2 or skips the drop; after drop 1 the
  big Muncher over the cell makes jumps fatal. No Goomba, Dry Bones or icicle path is touched by any of it.
- **2: no difference with seeds 5 and 99 against 4, to 14,592** (16 Goombas, Dry Bones, icicle, Mario, bit for bit).
  But `SMM2_SEED` does not reach the gameplay generator: its states (and the Goombas' draws) are the same with every
  seed, so this test says only that the generators the seed does change do not matter.
- **3a: jumping over the 12,233 opening works (he stays up), but no Goomba is ever fired** while he is up there, the
  icicle does not drop, and when he falls at the next hit (12,754) he lands on the big Muncher at y 8.3 and dies.
- **3b: the pen cannot be reached.** Walking left from gap row 15 stops at x 216.5 against the screen's left edge.
  Of the two donuts in the star room's floor, (227, 14) leaves him standing (500 updates; corrected 2026-12-05: the
  donut does fall, and under it is a mushroom platform's cap, see (b)), (233, 14) falls onto the spike trap under it
  and he dies.
- **4: the surface at y 5.0 is the lift** (profile 8, course object id 11 at (210, 4), width 3): 1,051 of 1,053 such
  landings in `ms16` are within its span.

## 1. Mario's inputs in the cell

### LEFT held through (two full runs)

`d_left12320`: `wait.pad` with LEFT from script position 12,320 to the end; `d_left12321`: from 12,321
(`left_hold.pad` is the first). The icicle's leaving update for each of the 60 drops, against `cell1`:

| Run | On time | One late | Other |
|---|---|---|---|
| `d_left12320` | 9 (drops 3, 4, 6, 13, 34, 38, 51, 52, 59) | 51 | none |
| `d_left12321` | the same 9 | 51 | none |

The two runs differ only at drop 1 (both late, from different jitter phases); from drop 2 on Mario's position at
every hit is the same in both, bit for bit.

**The rule** (*seen* in all 60 + 60 drops and the probes; mechanism in the code *not read*):

- Holding LEFT at rest, Mario's x cycles with period 6: 235.5000, 235.5000, 235.5063, 235.4937, 235.5063, 235.5063
  (tiles), the first 235.5000 three updates after LEFT reaches the game (LEFT at script position s reaches it at s + 1).
- A drop is **on time** when the hit falls on the 235.5063 that follows the two 235.5000 (Mario at 234.494 at the hit
  + 16, as standing still); on any of the other five phases he reaches 234.494 at + 17 and the drop is **one late**.
  Six phases, 9 + 10 + 10 + 14 + 8 + 9 drops, every one as the rule says.
- With LEFT started at script position s (no shift since), the on-time hits are s + 6 + 6k. Each shift restarts the
  jitter: he is back at 235.5063 at the hit + 32 and the cycle restarts there, so with LEFT held through a hit, the
  next drop is on time exactly when **(this hit - previous hit) mod 6 = 0**, whatever Mario did before. That is why
  the two runs agree from drop 2 on.

**Choosing drop by drop** (`d_sel1`, `left_select.pad`, to 14,300): LEFT from the hit - 31 to the hit + 40 at drop 2,
nothing at drop 3, hit - 31 at drop 4, hit - 30 at drop 5. Predicted late, on time, late, on time; seen exactly that
(13,050, 13,361, 13,662, 13,922 against 13,049, 13,361, 13,661, 13,922). So for every drop independently: no LEFT
(or LEFT with the hit on the on-time phase) = on time, LEFT started at hit - (6k + 1..5) = one late.

**Other inputs** (`d_sel2`, to 14,300): RIGHT held from hit - 31 to + 40 (drop 2), DOWN held (drop 3), LEFT and RIGHT
alternating every update (drop 4), LEFT pressed only from the hit + 5 (drop 5): all four drops on time, Mario at
234.494 at the hit + 16 each time. No "one early" anywhere, and nothing but a jump gave two late.

**Goombas untouched**: in `d_left12320`, `d_left12321`, `d_sel1` and `d_sel2` every Goomba (by firing order) and the
Dry Bones have the same logged position as in `cell1` at every update up to the
end of the comparison (30,525 for the full runs; at 30,526 the title-screen course restarts and the logs part, as
Mario's position differs there). Only Mario and the icicle differ.

**The big Muncher** (profile 68) is at y 2.5 over x 234.5..236.5 from 12,892 to the end in `d_left12320`, so a jump
after drop 1 runs into it (as in the earlier `jump` probe).

### Drop 1: timed jumps (`d_j1_<A position>`, to 12,900)

One update of A at script position p (A reaches the game at p + 1; airborne from p + 2, 20 updates). Hit 12,754.

| A at | Lands | First x < 234.5 | Icicle leaves | Delay |
|---|---|---|---|---|
| (standing, `cell1`) | - | hit + 16 | 12,796 | 0 |
| 12,747 | hit + 15 | hit + 17 | 12,797 | +1 |
| 12,748 | hit + 16 | hit + 17 | 12,797 | +1 |
| 12,749 | hit + 17 | hit + 18 | 12,798 | **+2** |
| 12,750 | hit + 18 | never (234.506) | - | skipped |
| 12,753 | hit + 21 | never | - | skipped |

In the air the right blaster pushes him only to 234.506; landing, the conveyor carries him to 234.494 only while it
still runs left (up to about hit + 18). So drop 1 can be 0, +1, +2 or skipped; *inferred*: no later delay, since a
landing at + 18 already misses. Not tried: a jump combined with LEFT.

## 2. The random seed

`recomp/run_course.sh` passes `SMM2_SEED=${SMM2_SEED:-4}` with `SMM2_SEED_ALL=1`, so the seed can be set from the
environment; no change was needed. `d_seed5` and `d_seed99`: `wait.pad` to 14,600, log line "global random seed 5"
(99).

- Goombas (all 16 fired by then), Dry Bones, icicle and Mario: **identical to `cell1` bit for bit** over 12,200..14,592
  for both seeds.
- **But the gameplay generator is not reseeded by `SMM2_SEED`.** In `rng.bin` the states at the per-update site
  main+0x1140980 (38,213 calls), the Goomba create sites main+0x128712c / 0x1287184 / 0x12871ac (104 calls each) and
  main+0x13b3fd0 / 0x13b40e0 are identical across seeds 4, 5 and 99 (that generator's first call is at update 1,810,
  state 98730856 4e14b8df b78a5cd5 f5681644). What the seed changes: the Goombas' second generator (main+0x12873bc),
  the start-up sites (main+0x168c6fc.. and others at update 0), the 1,985 brick/Bob-omb sites, main+0x13cbe20.
- So: the generators that `SMM2_SEED` reaches, including each Goomba's draw from the second generator, do not change
  the output. Whether the gameplay generator's values matter is **not tested**: it is seeded by the game (from the
  course or a fixed value; where is not found), and testing it needs a hook that overrides its state, which is a
  change in `recomp/patches/` (not made). *Inferred*: if it is seeded from fixed data, it is the same on a console,
  and the lock is deterministic either way.

## 3. Two ways around the lock

### (a) Staying up over the opening at 12,233 (`d_up12228`, `stay_up.pad`, to 13,400)

One update of A at script position 12,228, at the waiting spot. Mario is in the air 12,230..12,251 (top y 15.28 at
12,240) and lands back on the red block at 12,252: **he stays up**. Then:

- **No Goomba is fired** (none in the log to 13,376; `cell1` has the first at 12,301). The Dry Bones' path differs
  from 12,490. As in `wait1`, *inferred*: the blasters are off screen.
- **No icicle drop** at 12,754 (none at all to 13,376).
- At 12,754 the red block opens again and he falls (12,755 on), **lands at y 8.32 at 12,785 on the big Muncher** (at
  (236.8, 6.2) then; screenshot 12,800) and dies: frozen 12,785..12,830, the death hop at 12,831, then the course
  restarts (Mario at (4.5, 2) from about 13,190). He never reaches the cell. No Goomba is near his column, there
  being none.

### (b) To the left from gap row 15 (`d_pen_probe`, to 2,600; `d_donut227`, `d_donut227b`, `d_donut233`, to 2,800..3,000)

- Walking left from (216.92, 15.08) (LEFT held 2,160..2,560) he moves up the slope to **(216.50, 15.50) and stops
  there**: that is the screen's left edge (screenshot 2,350: the view is x 216..240 and does not scroll back). The pen
  (x 212.5..214.5) is off screen. Not reached.
- **Donut (227, 14)** in the star room's floor: standing on it at x 227.56 from 2,304 to 2,800, he stays at y 15.0.
  First written here as "it does not fall"; **corrected 2026-12-05** from the same log and a new run
  (`d_donut227c`, Mario placed at x 227.50, the tile's middle): the donut drops 47 updates after he steps on it
  (2,329 in `d_donut227b`, 2,348 in `d_donut227c`), falls out of the level, is back 136 updates later and drops
  again, and Mario does not move. The tile is also in the cap of a mushroom platform (object #855, x 224..228, row
  14), which is a floor of its own; the white tile with the vine in the screenshots is that cap. So there is no hole
  at column 227.
- **Donut (233, 14)**: standing at x 233.47 from ~2,370, it sinks from ~2,395 (screenshot 2,400), he lands on the spike
  trap at (233, 13) at ~2,410, freezes and dies (death hop at ~2,455; restart ~2,790).
- Nothing else below the star room was reachable in these probes; not tried: the vines (x 227 and 234..237) or other
  routes from higher rows.

## 4. The surface at y 5.0 under the left arm

The **lift**: course object id 11 at tile (210, 4), width 3 (#677), live profile 8, y 4.5, its top at y 5.0. It moves
on its own between centre x 207.5 and 213.5 (so its right edge reaches 215.0), the same path in `cell1` and `stars3`
(28,626 updates equal). In `ms16`, 1,053 of 6,797 star landings are at y 4.9969, at star x 212.49..215.51; 1,051 of
them are within the lift's span at that update (star x minus lift centre -1.0 .. +2.0); the other 2 are 3.5 and 4
tiles right of it (not looked at). `ms32` the same (2,185 at y ~5.0, star x - lift centre up to 5.5 for a few). The
Goomba blasters' column (x 214) is not it: no actor stands there (the blasters run at x 216.5).

## Runs

All in `extracted/levels/RRB-LMG-Q4G/runs/`, with `LOCK_LIVE_OUT` (from 12,200, or 1,900 for the route probes),
`LOCK_DIE_OUT`, `TRACE_LEN=0x240`, seed 4 unless named; the item 1 and 2 runs thinned to profiles 95, 47, 162, 68.

| Run | Input | To |
|---|---|---|
| `d_left12320`, `d_left12321` | `wait.pad`, LEFT from 12,320 / 12,321 to the end | 31,500 |
| `d_sel1` | LEFT around drops 2, 4, 5 (`left_select.pad`) | 14,300 |
| `d_sel2` | RIGHT, DOWN, LEFT/RIGHT alternating, late LEFT at drops 2..5 | 14,300 |
| `d_j1_12747` .. `d_j1_12753` | one A at drop 1 (12,747, 12,748, 12,749, 12,750, 12,753) | 12,900 |
| `d_seed5`, `d_seed99` | `wait.pad`, `SMM2_SEED` 5 / 99 | 14,600 |
| `d_up12228` | `stay_up.pad`: A at 12,228 at the waiting spot | 13,400 |
| `d_pen_probe` | LEFT along gap row 15 | 2,600 |
| `d_donut227`, `d_donut227b`, `d_donut233` | stop on the floor donuts (227, 14) (first try overshot to 228.6) and (233, 14) | 2,800..3,000 |
| `d_donut227c` (2026-12-05, `build/smm2_rrb7`) | walking entry, then `LOCK_WARPS=2300:3640:240` puts Mario on the middle of the donut (227, 14); no input after | 3,000 |

## Commands

```bash
C=levels/RRB-LMG-Q4G/cell_inputs.py; R=extracted/levels/RRB-LMG-Q4G/runs
.venv/bin/python -I $C drops $R/d_left12320 $R/cell1        # the 60 drops against cell1
.venv/bin/python -I $C phases $R/d_left12320 $R/cell1       # grouped by jitter phase, and the mod-6 rule
.venv/bin/python -I $C same $R/d_seed5 $R/cell1             # first update where Goombas, Dry Bones, icicle, Mario differ
.venv/bin/python -I $C mario $R/d_up12228 12226 12260
```
