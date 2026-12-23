# LGN-544-TLF: "Magikoopa Mania 1"

## Status

- **Stage:** 1 analyze (first pass, 2026-12-21)
- **In one sentence for the player:** How it works is known, but not yet whether it can be opened: six rooms, and in each one a pattern of ducking has to steer about ten Magikoopas into the bombs.
- **Verdict:** not reached. The odds below are a rough figure from three events, not a count.
- **Running now:** nothing.
- **Next step:** count the odds over many random duck patterns; run column 3 and the exit; find a way through the water
  corridor that a person repeats exactly ("Assessment", at the end).

## About the course

Maker WΑLUIGΙ, who also made VX7-DB5-7XG "Magikoopa Mania 2" (uploaded 2025-12-08) and
N7Q-04Y-GSF "Magikoopa Mania 3" (2025-12-17, solved here). Uploaded 2025-11-28, the first of the three. NSMBU style, sky main area, forest sub-area with water, time
limit 500. Description: "Magikoopa rooms you either win or lose. Chance of winning is (.5)^6=1.5% GL". Tags Standard,
Single player. At download (2026-12-21) it had 0 clears in 25 attempts; the maker's upload clear took 8:11.898
(`course/level_info.json`). The community's chaos-lock sheet lists it as an RNG chaos lock, rated hard, unbeaten. In
the community's view Mania 1 and 2 are less open to the trick that opened Mania 3, because on these two the projectiles
matter as well.

**Goal:** reach the goal after defeating at least 59 Magikoopas (clear condition magnitude 59).

**State (2026-12-21, first pass, no simulator, no search):** in smm2recomp, the route, the machine and the input are
worked out. Short version: it is Mania 3's room, made six times over. Three columns, each with an upper and a lower
room. Each column's 12 Magikoopas come from blasters and are killed by Bob-ombs when an ON/OFF block, hit by a clock,
turns the dotted blocks around the Bob-ombs solid. Mario's input is the same as in Mania 3: duck or not on each
bounce. The assessment is at the end.

Everything below was *seen* in smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`) unless it says otherwise. Times
are pad-script updates. Runs and the title mod are in `extracted/levels/LGN-544-TLF/` (git-ignored): `title_mod`,
`runs/{a..h,duck,t1..t6}`. The course came from the Wizulus mirror (`https://smm2.wizul.us/mm2/level_data/LGN544TLF`
and `/level_info/`) because tgrcode.com answered 502; its CMAC and CRC check out. Map: `python3 -I tools/course_map.py
levels/LGN-544-TLF/course/course_data.decrypted.bin main|sub`. The Wizulus viewer draws both areas.

## Layout and route

`route.pad` reaches room 1's upper cell on update 1,029 (runs `e`, `t2`).

- **Main area** (28 x 27, sky): start, then a pipe into the sub-area (update 133).
- **The WAIT box** (sub-area x 0..3, rows 17..24; coins spell WAIT): Mario rides a cloud block on a short track
  beside pipe B. Four coin blasters (x 7..10, row 4) draw once per update each while they are on screen (228..356
  on the route).
- **Pipe B** goes back to the main area. Mario falls onto main pipe C (DOWN), which leads to the sub-area's top
  corridor (from (27,26)). The corridor has stumps at x 28, 37 and 43 that need jumps, and water below (the
  sub-area's water reaches row 24). Door A (46.5,25.5) opens into room 1's upper cell.
- **Sub-area** (168 x 27, forest): three columns at x 55..73, 83..101 and 111..129. Each column has an upper room
  (rows 14..25) and a lower room (rows 1..12), 9 x 6 cells each. The cells have donut-block floors and pillars at even
  x, and Bob-ombs sit in dotted-block cells (56 Bob-ombs in all). Mario's cell is at the left of the column: at x 52 for
  column 1, standing on a bumper. A brick column (x 54) separates him from the room. The roof (row 26) and the
  divider (row 13) are brick rows, each with an ON/OFF block. Each column has four Magikoopa blasters on its right
  (x 74, 102, 130; rows 14..21) and two spiked-ball blasters, one per room (x 73.5, 101.5, 129.5; rows 25.5 and
  12.5).
- **Exit:** door D / pipe (139.5,20.5), then main pipe D and the goal.

## The machine (runs `e` to `h`)

- **Blasters.** Each of a column's four blasters fires three Magikoopas, in waves at entry + 80, + 270 and + 460, and
  fires again to replace any that die: 12 are alive at a time. They follow the camera. After the upper event, when
  Mario drops to the lower cell, the same Magikoopas teleport into the lower room (run `h`: all 12 in the upper rows
  from 8,000 to 9,500, in the lower rows from about 10,000). So both rooms of a column use one set of 12, topped up.
- **Clock.** A spiked-ball blaster at the top right fires every 190 updates. Each ball breaks the next roof brick
  (breaks 203 updates apart), and the 11th ball hits the ON/OFF block. Column 1's upper event came at 3,149 (entry
  1,029 + 2,120); column 2's at 9,747 (entry 7,627 + 2,120). The lower room has its own clock along the divider:
  column 1's lower event at 7,357 (entry + 6,328), column 2's at 13,765 (entry + 6,138). Those two differ by one
  ball period, so the lower clock does not simply start at entry; it may start at Mario's drop (not checked).
- **The event.** At ON to OFF the blue dotted blocks around the Bob-ombs turn solid. The Bob-ombs explode and kill
  the Magikoopas in those cells. Then Mario's cell opens: he drops through a shaft (lift on a track, bumper) to the
  lower cell, and after the lower event he takes door B into the next column.
- **Columns are independent apart from the generator.** Taking door B removes all of the previous column's
  Magikoopas (last seen 7,626 in run `h`), and the next column's blasters and clock start fresh. The upper event
  again came at entry + 2,120.
- **Kills with no input:** column 1, 3 upper and 0 lower; column 2, 2 upper.

## Input and generator

- **Bounces.** In the upper cell Mario bounces on the bumper 44 times, 48 updates apart. In the lower cell there are
  first 14 quick bounces 4 updates apart, then about 48 bounces 80 apart. Each bounce draws once at site 0x156e064,
  the same bounce-pose pick as Mania 3's note block.
- **Ducking stops the draw** (run `duck`): holding DOWN through room 1's upper room gave 0 bounce draws in updates
  1,040..3,100, against 43 in the idle run `f`. Mario stays put (y 341.46). Mania 3's duck-or-not input carries over.
- **Magikoopas** draw at the same sites as in Mania 3: pick 0x11340a4/0x11340fc/0x1134124/0x1134164; cycle
  0x1132e38/e84/ea4/edc, 0x1133428 and 0x1132a30; shot 0x112f2a8 and 0x112ed48; initial wait at spawn 0x1134d18. New
  actors draw three times on their first update (0x128712c/0x1287184/0x12871ac).
- **New: magic changes the room.** Magic shots (profile 275) aim at Mario and hit the x 54 brick column. A hit turns
  a brick into an enemy by a draw (sites 0xdd66a0, 0x12827e8): profile 138 at 1,455 and 1,913, profile 242 at 2,391.
  The 242 walked into cell x 55. Mania 3 had no such link.
- **One generator for the sub-area.** It starts at Mario's first entry (16 draws for the actors there at 133) and is
  not reset when he comes back through pipe C. So everything he does in the sub-area before room 1 sets the
  generator's position at room 1. The index was 606 at arrival (1,029) and 2,234 at column 1's upper event (3,149).

## The approach, for a person (2026-12-21, runs `e`, `t1`..`t6`, `approach_cmp.py`)

The question is whether a person can reach room 1 with the generator at a known index, as Mania 3 allowed (there the
lock's area had nothing drawing before arrival). Variants of `route.pad`:

| Run | Change | Coin draws | Corridor draws | Room 1 arrival | Index at arrival |
|---|---|---|---|---|---|
| `e` | none | 516 (228..356) | 74 | 1,029 | 606 |
| `t1` | DOWN at pipe B held from 300 (14 earlier) | 300 (228..302) | 74 | 1,029 | 390 |
| `t2` | DOWN from 332 (18 later) | 516 | 74 | 1,029 | 606 |
| `t3` | whole route 10 updates later | 516 (238..366) | 74 | 1,039 | 606 |
| `t4` | corridor started 5 later | 516 | 74 | 1,034 | 606 |
| `t5` | corridor jumps: A 10, then RIGHT 30 (route: 15, 25) | 516 | 104 | 1,026 | 636 |
| `t6` | corridor jumps: A 22, then RIGHT 18 | 516 | 60 | 1,007 | 592 |

- **The sub-area runs relative to Mario's entry into it** (`t3`: everything 10 later, same index).
- **The WAIT box is safe for a person.** With DOWN held, Mario enters pipe B the next time the cloud brings him level
  with the pipe's top. The passes come 54 updates apart: `t1` caught the pass before, with 216 = 54 x 4 fewer coin
  draws, and `t2` caught the same pass as `e`. So "hold DOWN, enter on the second dip" gives one exact count.
- **Door A is safe.** Nothing draws between the corridor's last draw (996) and the arrival, and the room runs
  relative to entry.
- **The corridor is not safe yet.** Its draws are splashes (0x15f2520, 0x15f2a08) and bounce poses (0x156e064)
  caused by Mario's own jumps. The count changes with how long A is held (60, 74 and 104 draws), though not with
  timing alone (`t4`). Ways round it, none tried: a corridor movement that always gives the same splashes; a path
  that never touches the water; or reading the generator's index off something visible early in room 1 and picking
  that room's input from a table.
- **Door B** (into the next column) is pressed in the lower cell, where the Magikoopas keep drawing. In column 1
  (run `h`), between the lower event (7,357) and the door, the draw-free windows were 11, 9 and 9 updates, plus the
  33 of the door's own transition. Those windows come from the Magikoopas' cycles and so depend on the input; a
  search can ask for a wide one. The next column runs relative to entry, so only the index matters.
- **The 14 quick bounces** at the start of each lower cell (4 updates apart) cannot be chosen by a person one by one.
  A hand-playable input leaves them all plain or all ducked.

## Assessment (2026-12-21)

- **How it compares with Mania 3.** Mania 3 was one event: 16 placed Magikoopas, 15 to kill, 160 bounces, and nothing
  drawing before arrival. Here there are six events (two per column), each with up to 12 Magikoopas from blasters, and
  59 kills are needed of at most 72: about 10 per event. Rooms have fewer bounces (44 upper, about 48 lower). The
  generator's position at each column's entry depends on everything before it.
- **Odds by chance.** With no input, 0 to 3 of 12 died per event (about 0.13 each). Ten or more of 12 in one event
  is then about 7e-8, and all six together far below anything brute force reaches. The kill cells are presumably
  where the maker's own Magikoopas stood at each event, as in the other chaos locks here, so no input is better than
  chance unless it is searched for. This is a rough figure from three events.
- **Why a search should still be cheap.** An event's outcome depends only on the index at the column's entry, the
  bounces since, and (for a lower room) the upper room's survivors. A search can therefore go one event at a time:
  upper-room inputs that kill 10 or more, then lower-room inputs from each of those states, then the next column from
  whatever index door B gives. With 2^44 upper-room inputs and odds near 7e-8, each event should have on the order
  of a million winning inputs, and finding one takes some 10^7 to 10^8 trials. On the 3080 Ti, at rates like Mania 3's
  search (about 10 GPU-hours for a much harder single event), that is minutes to an hour per event. The real cost
  is an exact simulator.
- **Hand play.** The room input (duck or not, 48 or 80 updates apart) is the kind that was played by hand on Mania 3. The
  WAIT box and door A are safe. Door B needs a press inside a window of about 10 updates, which is tight but can be
  cued and can be widened by the search. The corridor is the one open problem (above).
- **Time.** The machine needs about 6,330 updates (105 s) per column (column 3 not measured) plus about 17 s of
  approach, against a limit of 500 s; the maker's clear took 492 s. The timer should not bind if doors are taken
  promptly.

**What carries over:**

- The recomp tooling as is: title mod, `run_course.sh`, the RNG and live-actor logs and their readers, the trial loop
  (`LOCK_TRIALS`) and `LOCK_RNG_KICK` for setting an index.
- From Mania 3:
  - The Magikoopa model (`levels/N7Q-04Y-GSF/locksim.c`, `gpu/lockmodel.h`): same functions and draw sites.
  - The kill-zone findings, to be rechecked in this geometry.
  - The duck rule.
  - The steering and GPU search code.
  - `make_pad.py`, `make_duck_pad.py`, and the hand guide and cue video builders, with new constants.
- From 3V8-C74-BMF: the Bob-omb and course-collision pieces of `sim/`, and the per-update checkers (`memtrace.py`,
  `oracle.py`, `LOCK_TRIAL_DUMP`).

**What is new:**

- Magikoopa blasters: spawn waves and refills.
- Teleport picks in this geometry: donut floors, pillars, dotted cells, and a camera that moves between rooms.
- Magic hitting the brick column, the brick-to-enemy change, and the enemies it makes (profiles 138, 242).
- The spiked-ball clock and roof bricks: fixed unless magic breaks roof bricks, which is not checked.
- The bumper's bounce cycle.
- The lower room's clock.

## Open questions

- A corridor technique, or route, with a fixed draw count; otherwise the read-and-choose idea.
- What starts the lower room's clock.
- Whether magic can break roof or divider bricks and so move an event.
- Column 3 and the exit, not yet run.
- Per-event kill odds from more than three idle events.

## Files

| File | What it is |
|---|---|
| `course/` | The served course, decrypted copy, and server listing (2026-12-21). |
| `route.pad` | Start to room 1's upper cell (arrival 1,029, index 606), then 100 idle updates; lengthen the last line to watch the room. |
| `approach_cmp.py` | Draw counts before room 1 for a set of runs (the table above). |
