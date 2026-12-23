# VX7-DB5-7XG: "Magikoopa Mania 2"

## Status

- **Stage:** 1 analyze (first pass, 2026-12-21)
- **In one sentence for the player:** A harder relative of Magikoopa Mania 1, under water and with a seventh room that is not understood yet.
- **Verdict:** not reached.
- **Running now:** nothing.
- **Next step:** LGN-544-TLF first (the same rooms, easier), then the Roy room.

## About the course

Maker WΑLUIGΙ: the second of his three Magikoopa locks, after LGN-544-TLF "Magikoopa Mania 1"
(2025-11-28) and before N7Q-04Y-GSF "Magikoopa Mania 3" (2025-12-17, solved here 2026-11-12). Uploaded 2025-12-08.
NSMBU style, sky main area, underwater sub-area, time limit 500. Description: "Now with more precision and Roy.
Chance of winning .5^7=.8%". Tagged Puzzle solving. At download (2026-12-21) it had 0 clears in 280 attempts; the
maker's upload clear took 8:01.255 (`course/level_info.json`). The community's chaos-lock sheet lists it as an RNG
chaos lock, rated hard, unbeaten.

**Goal:** reach the goal after defeating at least 56 Magikoopas (clear condition magnitude 56).

**State (2026-12-21, first pass, no simulator, no search):** in smm2recomp, the route and three columns of rooms are
worked out; they are Mania 1's rooms underwater (`levels/LGN-544-TLF/README.md`, read that first). A seventh room,
with five Roys holding keys, is not worked out. The assessment is at the end.

Everything below was *seen* in smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`) unless it says otherwise. Times
are pad-script updates. Runs and the title mod are in `extracted/levels/VX7-DB5-7XG/` (git-ignored): `title_mod`,
`runs/{a..e}`. The course came from the Wizulus mirror (`https://smm2.wizul.us/mm2/level_data/VX7DB57XG` and
`/level_info/`) because tgrcode.com answered 502; its CMAC and CRC check out.

## Layout and route

`route.pad` (run `e`) goes from the start through all three columns into the Roy room, taking each door at an
arbitrary time after the column's last event, and then idles until the timer runs out.

- **Main area** (108 x 27): custom autoscroll, spikes, clouds, Thwomps, Munchers. All eight doors are key doors
  (flag 0x80000). Holding RIGHT for 110 updates from update 40 reaches the pipe at about update 150. Holding RIGHT
  longer carries Mario back into a Fish Bone near the pipe, and he dies.
- **The pipe drops Mario straight into column 1's upper cell** (x 1). Nothing in the sub-area draws before that.
- **Sub-area** (168 x 27, underwater): three columns at x 0..24, 29..52 and 57..80, each an upper and a lower room of
  8 x 6 cells. Bob-ombs: column 1 has 8 upper and 10 lower; columns 2 and 3 have 9 and 9; 54 in all. One-way walls
  at x 4..5 stand between the brick column and the cells. Each column has four Magikoopa blasters (x 23, 51, 79) and
  a spiked-ball blaster per room (rows 25.5 and 12.5). Columns 1 and 2 also have a coin blaster per room
  ((22.5,23.5), (22.5,1.5), (50.5,23.5), (50.5,1.5)); column 3 has none.
- **The Roy room** (door from column 3's lower cell to (85.5,23.5)), then a key door (85.5,21.5) to (114.5,25.5), a
  saw, 1-UPs, a pipe (127.5,7.5), and the main area's key doors.

## Columns (run `e`, no input)

| Column | Entry | Upper event | Lower event | Kills |
|---|---|---|---|---|
| 1 | ~160 | 4,454 | 8,232 | 0 upper, 3 lower |
| 2 | ~8,660 | 11,241 | 15,126 | 1 |
| 3 | ~15,660 | 18,656 | 21,646 | 2 |

- The machine is Mania 1's: blasters keep 12 Magikoopas, a spiked-ball clock hits each room's ON/OFF block, and
  dotted blocks solidify around the Bob-ombs. The counter read 6/56 on reaching the Roy room.
- Unlike Mania 1, the events do not fall at the same time after entry in every column (upper event at entry +
  4,294, + 2,581 and + 2,996). Why is not checked.
- Mario bounces 88 times in the upper cell and about 72 in the lower, 48 updates apart. The duck test was done on
  Mania 1 only.
- **The coin blasters draw on most updates.** In column 1's lower cell, between the lower event and the door
  (8,232..8,660), the generator drew on 374 of 428 updates; the draw-free windows were 21 updates and the 33 of the
  door's own transition. Column 2's (15,126..15,660): 487 of 534, windows 14 and 33. Column 3's lower cell, with no
  coin blaster, had many windows (36, 31, 21, 19, 17, ...), mostly between draws at an unidentified site 0x12495e8
  (455 draws).

## The Roy room (run `e`, entered about 22,200 with 133 left on the timer)

- Mario's cell has a note block (85.5,20.5) under the key door (85.5,21.5). A pipe (87.5,25.5) gives a fire flower
  about every 200 updates, so Mario is Fire Mario.
- Five Roys (profile 227; course objects at x 90..98, row 14.5), each carrying a key, roam rows of donut blocks and
  cast magic (profile 285). Note-block hits are profile 36, fire flowers 243.
- The room has 85 donut blocks, 11 bricks, 6 dotted blocks and no Bob-ombs. A spiked-ball blaster (106.5,25.5) is
  its clock; the ON/OFF block (88.5,26.5) was hit at 26,386 (entry + about 4,190).
- No Roy died, no key came, and Mario stayed in the cell until the timer ran out.
- **Not worked out:** how a Roy is meant to die (fireballs, the dotted blocks, falling donut blocks?) and how its
  key reaches Mario.

## Assessment (2026-12-21)

- **Like Mania 1** (whose README has the reasoning): six events, 12 Magikoopas each, 56 of 72 needed (about 9.3 per
  event). No input killed 0 to 3 per event, about 0.13 a Magikoopa. The columns are separate apart from the
  generator's position, so a search can go event by event. Rooms have more bounces than Mania 1 (88 upper, about 72
  lower), so there is more input per event.
- **Easier than Mania 1 in one way:** column 1 starts from Mario's first entry into the sub-area, so it should run
  relative to that entry, as Mania 3 did (expected, not tested with a shifted run). There is no corridor problem.
- **Harder than Mania 1:**
  1. Every room is underwater, which the Mania 3 model never covered: the Magikoopas' movement and teleport checks,
     the Bob-ombs and Mario's bounce all have to be checked in water.
  2. The Roy room is a second, different lock (Koopaling behaviour, keys, fire flowers). Its size is unknown. The
     maker's description counts it as a seventh coin flip.
  3. Doors into columns 2 and 3 are nearly frame-exact: the coin blasters draw on almost every update in those lower
     cells. Each update's delay adds 2 draws. The windows seen were 21 and 14 updates, but whether they come every
     time was not checked.
  4. The timer is tighter: the maker took 481 s of 500. In run `e` Mario reached the Roy room at about 22,200
     after waiting 430 to 550 updates after each lower event, so taking the doors promptly would save about 25 s.
- **Reusable:** the same as for Mania 1. **New:** the same as for Mania 1, plus water and the Roy room.

## Files

| File | What it is |
|---|---|
| `course/` | The served course, decrypted copy, and server listing (2026-12-21). |
| `route.pad` | Start, through the three columns (doors at 8,600, 15,610 and 22,020), into the Roy room, idling to the end. |
