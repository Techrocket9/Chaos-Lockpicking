# RRB-LMG-Q4G: an invincible Mario in the cell

2026-12-03, smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). The question: if Mario collects a Super Star himself
and arrives in his cell invincible, does he destroy the two coin blasters that wall him in (and so bypass the lock)?
Everything is *seen* in the runs named unless marked *inferred*. Runs in `extracted/levels/RRB-LMG-Q4G/runs/sp_*`,
scratch pads in `extracted/levels/RRB-LMG-Q4G/pads/`.

**In short.**

- **Invincibility lasts 659 updates** (counter starts at 660). A counter at Mario's object + 0x27d4 (s32) is set to 660 on the update he
  touches the star and falls by one every update except once (121 -> 119 at the touch + 540, in both runs); it is non-zero on the touch and the 658 updates after it (659 in all) and 0 from the touch + 659.
- **Route to a star**: from gap row 15, a jump hits (218, 16); its star rises into row 17, slides right and goes up the
  donut column at x 227; Mario walks to x 227 in row 15 and climbs the vine there (UP), meeting the star in row 17.
- **No: an invincible Mario does not destroy the blasters.** He lands between them at 12,291 with the counter at 335,
  touches them (abutting, as always) and nothing happens: same positions, no death call, and the run is bit for bit
  the zero-star run `cell1` (Mario, Goombas, Dry Bones, icicle). Holding LEFT in the cell while invincible (he then
  abuts the left blaster too) changes nothing either.
- **The opening on the chute's right side does not let him out.** RIGHT from 12,251 moves him 0.04 tile for three
  updates; RIGHT + Y from 12,232 gets him onto something at y 10.0 for three updates, a bumper throws him back twice
  and he falls into the cell 23 updates late. He ends in the cell both times, the star runs out there (12,625) and
  the drops are as in `cell1`.
- **Unexpected**: with that late arrival (12,314 instead of 12,291) the Goomba firing changed: the second Goomba came
  at 12,344 instead of 12,515 (`sp_right2`).

## 1. How long invincibility lasts

Found by comparing Mario's object (`TRACE_LEN=0x3000`) before and after the touch for fields that are constant
before and count afterwards (`sp_route5`, `sp_route6`): only + 0x27d4 does.

| Run | Touch (counter set to 660) | Counter 0 | Updates with counter > 0 |
|---|---|---|---|
| `sp_route6` | 2,238 | 2,897 | 2,238..2,896 (659) |
| `sp_late1` | 11,966 | 12,625 | 11,966..12,624 (659) |

Decrement 1 per update throughout (climbing, a fall, a walk, the fall into the cell), except a step of 2 from 121 to 119 at the touch + 540 (2,778 and 12,506), *inferred* the switch to the last, slower-flashing phase (not looked at).
The HUD and the flashing sprite agree (screenshots `sp_route5` 2,250: "1000" points over Mario, Mario flashing;
`sp_late1` 12,300: Mario flashing in the cell). *Not checked*: that the game's invincibility test reads exactly this
field (no code read); a star touched at 2,238 and a field set to 660 there is the evidence.

## 2. The route (`starpower_early.pad`, `starpower_late.pad`)

Probes `sp_route1`..`sp_route4` (to ~2,400..2,750) worked out the pieces:

- From rest in gap row 15 at x 216.92 (from ~2,015), RIGHT for 28 updates and one A at script position 2,058
  (Mario at x ~218.1, moving) hits (218, 16) at 2,061. Its star shows at 2,075 at (218.5, 16.0), rises to y 17.0 by
  2,108, slides right along row 17 at 1 px an update, reaches x 227 at ~2,244 and goes up the donut column there
  (bouncing a row at a time, as other stars do).
- **The vine at x 217** (from row 15, no donut at (217, 16)): UP while overlapping it grabs it (x snaps to 217.125) and
  he climbs at 1 px an update, **through the donut at (217, 18)** up to y ~18.6 (`sp_route2`). RIGHT on the vine moves
  him sideways in slow steps (0.75 tile, then 0.25, 0.75; ~60 updates to leave it, `sp_route3`); RIGHT + A from y 17.07
  jumps him into the block row 18 and he falls back to row 15 (`sp_route4`). Too slow to catch the star in row 17.
- **The vine at x 227** (rows 15 and 17, through the donut (227, 16)) is the one that works: walking right along row
  15 and pressing UP at x ~226.9 grabs it (x 227.125..227.25) and he climbs; the star coming up the column touches him.

Working sequence (`sp_route5`/`sp_route6`, early): A at 2,058 as above; idle 57 (he drifts to 219.55); RIGHT 90 (to
x 226.9 at 2,209); UP 35 from 2,206 (on the vine from 2,211); **star touched at 2,238 at (227.125, 16.78)**. He then
stands on the donut (227, 16) at y 17.0 (DOWN does nothing there), the donut drops under him after ~45 updates
(he is at y 15 by 2,314 holding RIGHT); RIGHT along row 15 reaches the waiting spot (235.506, 14.0) at 2,398.

`starpower_late.pad` (run `sp_late1`) is the same with 9,728 = 38 x 256 more idle updates in row 15 (the period of the
star room's springs, so they are where they were): touch at 11,966, on the waiting spot from 12,126, falls at 12,234
and lands in the cell at 12,291 (counter 335 then), all at exactly the early run's times + 9,728. Springs never bonked
him on this route. (Two attempts with a shift that is not a multiple of 256, to move the touch to ~12,114 so that he
would still be invincible at the first conveyor shift (12,754 + 16), were spoiled by spring bonks: `sp_fast1`,
`sp_fast2`.)

## 3. Does contact destroy the blasters? No

`sp_late1` (to 13,559, live log from 11,900):

- The blasters (profile 62) of the cell, serial 119 at (234.5, 1.0) and serial 121 at (236.5, 1.0), are there before,
  at and after the landing (12,285 .. 12,300 .. 12,400: unchanged), and ride the conveyor at the first hit as usual
  (12,770: 233.5 and 235.5; back by 12,800). Both live to the end of the run.
- `die.txt` has nothing after 12,234 (only the two cannons and the tall blaster crushed at 12,234, as in every run).
- Mario's fall and landing are identical to `cell1` update for update (12,230..12,300), and `cell_inputs.py same`
  against `cell1` finds no difference in Goombas, Dry Bones or icicle to 13,504; drops 1..3 leave at 12,796, 13,049,
  13,361 (as `cell1`). No kill.
- Contact: standing he is at x 235.5063, i.e. his right edge at 236.0, the right blaster's left edge (half-width
  0.4937). `sp_left1` (LEFT held 12,301..12,620, counter 0 from 12,625): x cycles with **period 5** while invincible,
  235.5063, 235.4937, 235.5063, 235.5025, 235.5031 (64 updates at 235.4937, his left edge exactly at 235.0, the left
  blaster's right edge). Blasters unchanged, `die.txt` unchanged. (Without the star the LEFT cycle has period 6,
  `cell_inputs.md`; *not checked* why it differs.)
- *Inferred*: a Bill Blaster is a solid that star power does not hurt; Mario can only abut it, never overlap it, and
  abutting on either side does nothing. *Not tested*: an invincible Mario at a conveyor shift (being pushed into the
  left blaster); the star runs out 129 updates before the first shift on any route that gets him to the waiting spot
  in time with the 256-period alignment.

So branch 3 of the question (walking free in the cell) does not arise.

## 4. RIGHT in the chute

**`sp_right1`** (`starpower_right12251.pad`: `starpower_late` with RIGHT from script position 12,251 to the end, to
13,551): RIGHT reaches the game at 12,252 (Mario's feet at y 10.72). He moves right 0.0068, 0.0138, 0.0206 tile in
12,253..12,255 (x 235.5475 at y 9.97) and is put back to 235.5063 at 12,256 (y 9.72): a solid at x 236 again below
y ~10. He falls on and lands in the cell at 12,291 as usual, invincible (counter 334), RIGHT held against the right
blaster. Everything else as `sp_late1`: drops 1..3 on time, Goombas as `cell1`.

**`sp_right2`** (`starpower_right12232.pad`: RIGHT + Y from script position 12,232, so from the opening of the red
block, to 12,932): he presses against x 236 (spike traps, harmless while invincible) and starts moving at 12,249 (y
11.47), reaches x 235.74 and **stands at y 10.0 for 12,256..12,258** (x 235.74..235.89), then is thrown back left and
up: x 235.49 at 12,261, y up to 10.74 at 12,267, right again to 235.90 at 12,271, back to 235.49 at 12,275, then
falls. Screenshot 12,256: Mario against the green bumper ring (x ~236..238.5, y ~9..11) under the four fixed icicles;
*inferred*: the bumper threw him back both times. **He lands in the cell at 12,314**, 23 updates late, still
invincible (counter 312), and stays there; the star runs out at 12,625 in the cell with nothing happening; drop 1
(12,754) leaves at 12,796 as in `cell1`.

**Unexpected: the late landing changed the Goombas.** First Goombas fired (prof 95 first seen at (217.0, y)):

| Run | 1st | 2nd | 3rd | 4th | 5th |
|---|---|---|---|---|---|
| `cell1`, `sp_late1` | 12,301 | 12,515 | 12,635 | 12,785 | 12,934 |
| `sp_right2` | 12,301 | 12,344 | 12,534 | 12,635 | 12,785 |

`cell_inputs.py same` against `cell1`: Goomba 1 differs from 12,344, Goomba 0 from 12,397, Dry Bones from 12,414. In
`sp_right1` (landing on time) nothing differs. *Inferred*: the Goomba blasters fire only when on screen, and
Mario's ~23 updates up at y ~10 moved the camera (as in `d_up12228`, where no Goomba was fired while he stayed up).
So when Mario reaches the cell is an input to the output phase, at least for the first few Goombas; whether this
reaches a usable handle (and whether it can be done without the star, i.e. without touching the spike traps at x 236)
is *not checked*.

## Odds and ends

- In `sp_late1` the HUD shows 1 coin and 1,100 points at 12,300 (1,000 for the star at 2,250 in `sp_route5`, coins 0
  then); where the coin came from was not looked at.
- The donut at (227, 16) holds Mario ~45 updates before it drops (`sp_route6`, 2,246..2,290). (227, 14) drops the
  same way but leaves him standing: a mushroom platform's cap is in the same tile (corrected 2026-12-05,
  `cell_inputs.md`, 3b).

## Runs

| Run | Pad | To | What |
|---|---|---|---|
| `sp_route1`..`sp_route4` | scratch | 2,400..2,750 | route probes (hit (218, 16), the vine at x 217) |
| `sp_route5` | scratch | 2,756 | star touched at 2,238 on the x 227 vine; counter found |
| `sp_route6` | `starpower_early.pad` | 3,000 | the same, then down and to the waiting spot; counter to 0 at 2,897 |
| `sp_late1` | `starpower_late.pad` | 13,559 | the route + 9,728: touch 11,966, landing 12,291 invincible |
| `sp_right1` | `starpower_right12251.pad` | 13,551 | + RIGHT from 12,251 |
| `sp_right2` | `starpower_right12232.pad` | 12,932 | + RIGHT Y from 12,232 |
| `sp_left1` | `starpower_left.pad` | 12,850 | + LEFT 12,301..12,620 in the cell, invincible |
| `sp_fast1`, `sp_fast2` | scratch | ~2,700 | failed attempts at a later touch (spring bonks) |

All with `LOCK_LIVE_OUT` (from 1,990, 11,900 or 12,200), `LOCK_DIE_OUT`, `TRACE_LEN` 0x3000 (early) or 0x27e0 (late).
