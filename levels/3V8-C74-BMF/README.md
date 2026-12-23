# 3V8-C74-BMF: "ForeverUncleared2(No Glitch/RNG)"

## Status

- **Stage:** done (2026-12-20)
- **In one sentence for the player:** Solved and cleared by hand on a Switch: hit eleven particular ?-blocks at the start, then follow the route.
- **Verdict:** opened. A win was about one input in 10^9; the search found three.
- **Running now:** nothing (the search was stopped on 2026-12-20).
- **Next step:** none. The player's guide is `HAND_GUIDE.md`; nothing else in this folder is needed to play it.

## About the course

Maker Hawke_, uploaded 2024-02-29. SMW style, ghost house, time limit 500. Description: "This level will
never be cleared. It doesn't use any bugs or glitches. >:)". At download it had 0 clears in 7,467 attempts. The
maker's own upload clear took 01:46.285 (`course/level_info.json`).

**Goal:** reach the goal after defeating at least 24 Bob-ombs (clear condition 0x48D111E0, magnitude 24).

**What it is:** the first "chaos lock" (Psycrow's overview: https://pastebin.com/raw/tX6tr7vV). The route is fixed
and almost automatic. What the player chooses is which of 38 ?-blocks to hit near the start. Their contents fall into
a chamber of bouncing Bob-ombs, and the level only opens if nearly every Bob-omb ends up dead. The sections up to "The
trial loop" were written in the first two days, before the simulator; "The simulator and the search" says what came
after.

**Solved on 2026-12-20.** Input `23c0120065` (upper row blocks 1, 3, 6, 7, 18; lower row blocks 2, 12, 13, 14, 15, 19)
clears in full played runs in smm2recomp, in any hit order and at any pace. The player's guide is `HAND_GUIDE.md`.
The last section below has the record.

Everything marked *seen* was observed in smm2recomp (v3.0.3, title-screen play). Times are pad-script updates
(60 per second; Mario arrives in the sub-area at about 180). Runs, title mods and test copies are in
`extracted/levels/3V8-C74-BMF/` (git-ignored): `runs/<name>`, `title_mod`, `title_mod_<variant>`, `variants/`; run
names below are folders in `runs/`. Everything else comes from the course data
(`python3 -I tools/course_map.py levels/3V8-C74-BMF/course/course_data.decrypted.bin main|sub`) and from Wizulus's
online viewer (smm2.wizul.us), which draws ?-block contents and object icons.

## Layout

Main area (240 x 27): the start, a pipe, and the goal. There is no ground between x 60 and 212.

- **Start (x 0..6).** The only way on is pipe A at x 7..8, right next to the start. An arrow points at it.
- **"SORRY" in hard and ice blocks (x 1..19, rows 8..12), and a Boo.** Hidden blocks at (4,6), (20,14), (21,16),
  (18,20) and (18,24) lead to door A at (18,25), which has a winged sideways spring over it. Its partner door hangs
  on the goal gate's right post at (232,7), over a spike trap at (232,4). A decoy (see "The door").
- **"NO" in spike traps (x 152..160, rows 16..20)**, over a big semisolid with 48 burners and two Boos. It sits in
  the empty middle of the area and no path leads there.
- **Skewer chamber (x 72..95, rows 13..26).** Pipe B comes out at (81..82, 21..22) pointing right, in front of a big
  skewer. A P-block at (83,20) is the floor under the pipe mouth; it is only solid while a P-switch is active. The
  25th Bob-omb is here: a lit one at (88,19), inside a square of track.
- **Goal room (x 213..239).** The goal gate (SMW style) is at x 230..232 on the goal ground. Between that ground and
  the room floor (x 213..226) is a 3-tile pit, with three hidden blocks at (225..227,3) above it. Pipe C points left
  out of the wall at (232..239, 11..12), nine rows above the gate, with two winged springs on short tracks in front
  of its mouth. There are also four 1-UPs circling a coin on a track loop.

Sub-area (vertical, 24 tiles on screen; the data is 48 wide and has ground and track out to x 29):

- **Track tops (rows 147..166).** A sealed, empty room. The tracks of the five big Bob-ombs reach up into it.
- **Big Bob-omb rows (127..146).** Five big Bob-ombs on vertical tracks that run through solid ground. Each track
  goes from row 166 down to row 122. An upward burner sits in the ground at row 125 under each one.
- **Start corridor (121..124).** Pipe A drops Mario into a pocket at (1..3, 122), under a downward one-way wall. The
  ON/OFF switch at (3,124) starts ON. It is walled in, so Mario cannot hit it. Row 123 is 19 ?-blocks holding
  springs (x 4..22). Row 121 is 19 ?-blocks holding P-switches (x 4..22). Row 122 between them is Mario's corridor;
  its five short track ends are where the big Bob-ombs arrive. At the right end, a downward one-way wall drops Mario
  into row 120.
- **Row 120 corridor, over a red ON-block floor (row 119), over seven grinders (116..118).** Red blocks at (0,118)
  close a one-tile shaft at x 0 that runs down to the chamber. Blue blocks (solid when OFF) line the left end.
- **"GOOD LUCK" in empty track (rows 100..114).**
- **One-way walls (row 98..99)**, all passable downward. The five parachute Bob-ombs wait on them at (12..16, 98).
- **The chamber (rows 83..97).** It has a floor of 21 note blocks and an empty rectangle of track. Two swinging claws
  each hold a spring, and winged springs ride short tracks.
  - 13 lit Bob-ombs. Each one is placed exactly on a frozen coin. Nine lava bubbles sit above them, one over each
    column of coins.
  - Three plain coins: (5,88), (20,85) and the one at the top of the shaft.
  - One ordinary Bob-omb at (2,86), placed exactly on a P-block that starts solid. A winged hard block rides a short
    track beside it.
  - The left column (x 0), top to bottom: Mario's landing cell at row 88 under a downward one-way wall; a P-block at
    (0,87) that starts solid; a hard block at (0,86); a downward one-way wall at row 85; the cell in front of pipe
    C at rows 83..84; a P-block at (0,82) that starts off. Pipe B (rows 87..88) and pipe C (rows 83..84) both open
    leftward into this column. There is also a Bill Blaster.
- **The P-switch.** A P-switch rides a track that starts inside solid ground at (26,87), outside the screen, under a
  sealed Muncher cell. The track runs down a closed shaft at x 26..28 and then winds up and down the empty space
  under the chamber (x 20..28, rows -1..80), about 380 tiles in all. It ends at (20,0).

## Bob-omb count

| Group | Where | How many | How it can count |
|---|---|---|---|
| Big, on tracks | sub, rows 128..166 | 5 | Automatic. |
| Lit, each on a frozen coin | sub chamber | 13 | Only on the second visit to the chamber, and only where the coin tile has been freed (below). |
| Parachute | sub, (12..16, 98) | 5 | Loose in the chamber. Each has to be on a coin tile when the P-switch fires. |
| Ordinary, on a P-block | sub, (2,86) | 1 | Automatic on the second visit. |
| Lit, on track, behind the skewer | main, (88,19) | 1 | Loads lit when Mario comes through pipe B, but he is carried out before it explodes. Not counted in any run so far. |

25 in all, 24 needed: every one in the sub-area.

## The route (seen)

1. **The big five clear themselves (counter 0 → 5/24).** The big Bob-ombs ride up their tracks, come back down at
   about 1,950, pass through the burner flames, ride lit into Mario's corridor (row 122) and explode at 2,197.
   The counter reads 5/24 with no input at all (`idlepocket`).
2. **That explosion opens the shaft.** It destroys all 38 ?-blocks and whatever is still inside them, and flips the
   switch to OFF. A Mario who walked right, dropped into row 120 and walked left onto the coin at (0,119) falls down
   the x 0 shaft when the red block under him vanishes, and lands at (0.5, 88) at about 2,320 (`shaft1/2`). A Mario
   standing on the red floor anywhere else falls into the grinders. A Mario still in the start pocket is shut in by
   the blue blocks.
3. **First visit to the chamber.** The chamber loads row by row as Mario falls past: the five parachute Bob-ombs at
   2,258, the lava bubbles from 2,262 to 2,302, the P-switch at 2,302.
   - The 13 lit Bob-ombs and the one on the P-block never appear: an actor made inside a solid tile is removed at
     once, without going through the game's death function, so it is not counted (and it can load again later).
     Test copies (`nocoin`, `nobubble`) showed it is the frozen coin that does this, not the lava bubble.
   - Each lava bubble falls once straight down its column, melting the frozen coins into plain coins, and is gone
     by 2,370. So when the parachute Bob-ombs land, about 2,700, the chamber has 15 plain coins and nothing lit.
4. **At 4,930 the track P-switch goes off without Mario.** It does not ride its track on this visit: it sits at
   (26.5, 87), creeps up 0.6 tile over 2,628 updates and is then pressed (by what, I have not looked). The update has
   been 4,930 in every run, whatever was hit. Left alone the P-switch lasts 540 updates. On that update:
   - every coin becomes a solid block. A Bob-omb overlapping one is crushed, **counts, and explodes on the same
     update**, and the explosion destroys the coin-blocks around it (see "The lock");
   - the P-blocks at (0,87) and (2,86) open, and the ones at (0,82) and main (83,20) become solid.
5. **Pipe B and back (`pipeb1`).** The P-block under Mario is gone, so he lands on the hard block at row 87, level
   with pipe B. Holding RIGHT from 4,940 takes him in. He comes out in the skewer chamber at 5,006 and without any
   further input is back in pipe B by 5,136 and in the chamber at 5,211. The 25th Bob-omb loads lit but Mario is gone
   before it explodes, so it does not count. The parachute Bob-ombs that were still alive are lost: their row is
   out of range when the chamber reloads.
6. **Second visit: the room has been refreshed.**
   - The Bob-omb at (2,86) loads now that its P-block is open. The winged hard block beside it crushes it at 5,268
     (counted), its explosion destroys the hard block at (0,86), and Mario falls through to (0.5, 83) at 5,289, onto
     the P-block at (0,82), in front of pipe C. This has happened the same way in every run.
   - A lit Bob-omb loads again wherever its coin tile is no longer a block, and explodes 296 updates later, at
     5,507 (counted). Where the coin is still there, the P-switch has it solid and the Bob-omb is removed again.
7. **Pipe C has to be taken before the P-switch runs out.** On this route that is at 5,785 (the pipe trips pause its
   timer). Then the P-block at (0,82) goes, Mario drops a row, and RIGHT no longer enters the pipe (`full1`).
   Everything that is going to count has to count before he leaves: leaving at 5,340, before the lit Bob-ombs had
   exploded, froze the counter at 8/24 (`route1`), against 13/24 when he stayed.
8. **Pipe C to the goal room (`route1`).** RIGHT at 5,320 takes him in. He comes out of the high pipe at 5,460, the
   winged springs throw him left over the gate and the pit, and he lands on the room floor and stops against the
   left wall at x 217.5. From there he has to come back across the pit to the gate (the hidden blocks at
   (225..227,3) are in the way or a help; not tried). The gate was a dotted outline, as it is until the count is met.

The maker's 106.3 s fits this route: the P-switch fires at 82 s and the window at pipe C closes at about 96 s.

## The lock

**Inputs: the 38 ?-blocks, and nothing else.** Pressing A under a block in the one-tile-high corridor hits it.
From row 122 Mario hits the spring blocks (row 123) and each spring pops out onto row 124. From row 120 he hits the
P-switch blocks (row 121) and each P-switch pops out onto row 122. A press with Mario centred under a block hits
that block only (`hitall`: 19 + 19 items from 38 presses); a press while straddling two hits both. The explosion
destroys the blocks, the red floor goes, and whatever was released falls past the grinders and the one-way walls
into the chamber. Contents of blocks that were not hit are destroyed. **When a block is hit does not matter:** the
same block hit 137 updates later gave byte-identical logs (`s6_delay137`). So an input is a set of blocks, 2^38 of
them, and any of them can be entered by hand at leisure.

**State: the five parachute Bob-ombs,** from their load at 2,258 to update 4,930. They sway down for about 450
updates, then walk at 0.5 px per update over the note-block floor and are thrown about by the chamber's machinery:

- Two winged sideways springs ("carriers") circle the track rectangle (x 5.5..21.5, rows 84..92) clockwise at
  1.5 px per update, one lap in 510 updates, 175 updates apart. Nothing disturbs them: on 4,929 they are at
  (5.5, 91.59) and (14.38, 84.0) in every run. Anything that lands on one rides it.
- Two swinging claws ride the same track, each starting with a spring in hand. They grab and throw what they touch,
  and where they are depends a little on what they have carried.
- Note blocks, the claws' two springs once dropped, and the Bob-ombs themselves.
- **What the input drops in.** A released item falls straight down its column at 4 px per update and, in the runs
  looked at, is soon riding a carrier (or bouncing in place on a note block). Two inputs that leave the same
  things riding the same way give the same run from then on: springs 9 and 15 alone end identically, and so do 14
  and 16. Otherwise one item changes where all five Bob-ombs are within a few hundred updates of their landing.

**Check: where and when the parachute Bob-ombs die.** The count that can be reached is

    5 (big) + 1 (P-block) + parachute Bob-ombs killed + lit Bob-ombs whose coin tile got freed  ≥ 24

so all 18 of the last two groups (5 + 13). The 25th Bob-omb is a decoy: pipe B's exit is blocked while the P-switch
is on, the game sends Mario straight back, and he is gone 130 updates after that Bob-omb loads with a 296-update
fuse. What the 42 runs of the first two batches show, with no exception:

- A parachute Bob-omb dies by being crushed (death info 5 / 13), counts, and explodes on the same update. On update
  4,930 the crusher is a coin turning into a block. Earlier it can be the machinery (seen at the ceiling, row 97,
  and against the walls when many items are in the chamber).
- Its explosion removes the coins, or coin-blocks, within two tiles along the grid of the tile holding the
  Bob-omb's centre (|dx| + |dy| ≤ 2), whenever it happens. The lit Bob-ombs that load on the second visit are
  exactly the ones on those tiles (`analyze.py`: 0 mismatches in 42 runs).
- The second visit loads up to row 96 and not row 97 (test copy `test96`), so all 13 lit tiles are in range and the
  parachute Bob-ombs' own row is not.
- Crushing by a coin needs more than a touch: a Bob-omb whose feet were 0.72 tile above the coin's bottom lived, one
  at 0.67 died. The exact box is not worked out.

So the level opens when the five parachute Bob-ombs have all died by 4,930 and their five explosions between them
reach all 13 lit tiles. **Correction (2026-11-16, acc6): a death after 4,930 counts as well and its explosion frees
tiles too** (full run 0042100201: a Bob-omb crushed on 4,941 next to (23, 86), and that lit Bob-omb loaded on the second
visit; `sim/chamber.md` "acc6 round"). The lit Bob-ombs load after 5,100, so the window runs at least to 4,946. There are 324 sets of five centre tiles that do it. Every one has a death centred on (18,86)
and one within reach of (23,86); on the left, three deaths from 27 combinations such as (5,88) + (4,93) + (7,96) or
(4,89) + (4,95) + (9,96). The set made only of coin tiles is unique, (5,88), (4,93), (7,96), (18,86), (23,86), and
is presumably the maker's own: the plain coin at (5,88) is there because a sixth frozen coin was not needed.

Some of those places are where the machinery holds things on update 4,930. A Bob-omb riding the first carrier a
little left of centre is centred in (4,93); the plain run already has that one. The first claw's hand is at about
(5.7, 89.4), so what it holds hangs in (5,88); five of the 38 single-block runs crushed a Bob-omb there. The other
three, (18,86), (23,86) and (7,96), look like Bob-ombs in flight.

**Results so far** (`batch/singles.jsonl`, `batch/struct.jsonl`): no blocks 13; one block 6 to 14 (P-switch 20:
three crushed, 14); all springs 6; all P-switches 10; all 38 blocks 11 (four Bob-ombs crushed by the machinery
before 4,930, one left). Per Bob-omb, about one in five is crushed.

**How rare a win is.** From the first 4,100 search trials with 2 to 10 blocks, the chance that a given parachute
Bob-omb dies centred in a given needed tile is 1.7% for (5,88), about 0.6% each for (4,93) and (4,95), 0.44% for
(18,86), 0.26% for (7,96) and 0.09% for (23,86). Treating the five Bob-ombs as independent and summing over the 324
winning sets gives about **one input in 10^9** (7.5 x 10^-10), so on the order of 200 winning inputs among
2^38 = 2.7 x 10^11. In the one run looked at closely the Bob-ombs were in free flight right up to 4,930, bouncing over
the whole chamber every second or so, which is why. Changing one block keeps a given death in only about 2% of
cases, and no single block moves any of the five needed deaths by more than about a factor of 1.5 (P-switch 11
lowers the left-hand ones), so there is nothing to climb. The trial loop does about 4 trials a second on the Mac:
10^9 would take years. **The search needs a simulator several thousand times faster, or a much better idea.**

**Best so far: 20/24,** springs 4 and 10 with P-switches 9 and 21 (trial 1001000041; P-switch 16 in place of 21 ends
identically). Confirmed by full runs (`batch/verify.jsonl`). Four Bob-ombs are crushed on update 4,930, centred in
(18,86), (7,96), (4,95) and (5,89), freeing ten lit tiles. What is missing is the fifth Bob-omb within reach of (23,86)
and the fourth one tile over, in (4,89) rather than (5,89), for (3,88) and (4,91). It came from trying **every choice
of at most four blocks** (`batch/small4.trials.jsonl`, 82,978 of the 83,031 got a result): no win; predicted counts of
16 to 20 occurred 232, 85, 31, 8 and 2 times. None of the 595 one- and two-block additions to it keeps more than one
of its four deaths (`batch/nb1.trials.jsonl`).

That tail falls by about a factor of three per count, which suggested a win nearer one input in 10^7. **Measured
later the same morning on 117,000 trials (`enum5` so far, `night1`, `struct2`, `nb1`), it is about one in 10^8:**

| Event in one trial | Trials | Rate |
|---|---|---|
| a death centred exactly on (18,86) | 2,782 | 2.4% |
| a death within reach of (23,86) | 1,737 | 1.5% |
| both (all five right-hand lit tiles freed) | 44 | 3.8 x 10^-4 |
| all eight left-hand lit tiles freed | 2 | 1.7 x 10^-5 |
| both sides | 0 | product: 7 x 10^-9 |
| all five Bob-ombs dead by 4,930, anywhere | 33 | 2.9 x 10^-4 |

The right-hand pair behaves as two independent events (2.4% x 1.5% = 3.6 x 10^-4). Left and right are, if anything,
negatively related below the full sets (a right-hand pair is rarer when three or more left tiles are freed), so the
product is not an underestimate. Every Bob-omb death up to 4,930 in these trials is a crush (death info 5 / 13);
only 24 Bob-ombs died between 4,931 and 4,946, so one Bob-omb's explosion does not set off another. Expect on the
order of 10^8 trials for a win. Every choice of exactly five blocks (501,942) is running as `enum5` (about 35 hours on
the Mac alone); it has well under a 1% chance of holding one.

Before that, 18/24: every other spring from the left (4, 6, ... 22) and the last ten P-switches (13 to 22), trial
3ff0055555, confirmed by a full run (`batch/verify.jsonl`): four Bob-ombs crushed, centred in (4,92), (6,96), (18,88)
and (20,85), and eight lit tiles freed. It came from the 1,600 hand-repeatable patterns (`batch/struct2.trials.jsonl`:
runs of blocks from either end of each row, and every-other patterns), none of which wins. Before it, 17/24: springs
4, 6, 11, 13, 16, 17, 18, 19 and P-switches 9, 10 (trial 000300f285, also confirmed), crushed in (4,94), (8,96) and
(18,86).

Not checked: whether a released P-switch can be set off early (none was in these runs). Checked 2026-12-04: Mario
cannot shift the chamber's loading through how he falls (holding LEFT, pressing jump before the floor goes, pressing
into the shaft's wall: the same fall to the update and the same run).

## Reading a run

Hooks in `recomp/patches/lockhook.c` (v3.0.3 offsets, mostly from the recomp's own `mods/title_letters/spawn.c`):

- `LOCK_LIVE_OUT=<file>` (with `LOCK_LIVE_FROM=<update>`, `LOCK_LIVE_IDS=<profile ids>`): every live actor of
  Mario's area on every update: serial, profile id, x, y, vx, vy. Read with `tools/read_live.py`.
- `LOCK_DIE_OUT=<file>`: one line per call of the enemy base's death function (main+0x128e8f0). In the runs checked,
  the Bob-omb lines are exactly what the counter counts. The death info's words: 5 / -1 an explosion of its own,
  5 / 13 crushed.
- `LOCK_SCAN="N:v,N:v,..."` finds a counter in the heap from its known values. The Bob-omb counter was at
  0x7248d84a24 (and four copies) in `scan1`; `LOCK_COUNT_ADDR` copies a word into each live record. Whether that
  address is the same in every run is not checked, so scoring uses the death log.

Actor profile ids seen here: 136 Bob-omb, 137 big Bob-omb, 48 spring, 49 P-switch, 70 winged spring on track,
28 swinging claw, 40 hard block (winged, or being destroyed), 185 lava bubble, 36 a note block's bounce, 42 a
?-block being hit or destroyed, 43 a coin-block being destroyed, 23 one-way wall, 22 burner, 240 grinder, 67 Muncher,
46 skewer, 15 ON/OFF switch, 83 Mario.
Vtables (main+, v3.0.3; every profile's is in a run's `log.txt`): Bob-omb 0x28baeb8, spring 0x293c1a0, P-switch
0x29400f8, carrier 0x2940b48, claw 0x29427c0.

`make_pad.py` writes the pad for a choice of blocks; `batch.py` runs many and appends a summary of each to
`extracted/levels/3V8-C74-BMF/batch/<tag>.jsonl` (count, deaths, the five Bob-ombs at 4,929 and their paths);
`analyze.py` tabulates those and tests the explosion rule. Batches so far: `singles` (no blocks, then each block
alone), `struct` (all 38, all springs, all P-switches), `rand1` (150 random sets, each block with chance 0.5).

## The door

Door A is a decoy. With the door moved next to the start (`doorstart` copy, run `door1`), Mario comes out at
(232.5, 7), drops onto the spike trap three rows below and dies unless steered off it. If he is steered off, the
gate is still shut (it shows as a dotted outline until the count is met), and pipe C's mouth is nine rows up with
no floor in front of it, so it cannot be entered from this side.

## Not settled

- The unchecked points listed under "The lock".
- **What presses the P-switch at 4,930.** It is the track P-switch's own state change (`sim/item.md`: main+0x13e9680
  sets machine state 2), 2,628 updates after it loads on 2,302. Mario cannot move it: his fall into the chamber is the
  same whatever he presses.
- The data has objects stacked on the same tile (a Bob-omb on a frozen coin 13 times, a Bob-omb on a P-block) and
  ground and track outside the 24-tile screen width. I don't know how the editor was made to allow either.

## The trial loop (the fast evaluator, 2026-11-14)

A hand-written simulator turned out to be a large port (the chamber's actors share a big enemy base and collision
code, and the parachute sway alone is table-driven), so the first fast evaluator is the game's own code:

- `LOCK_TRIALS` (`recomp/patches/lockhook.c`, run by `recomp/run_trials.sh`): one hidden instance boots with **all
  38 blocks hit** and stops at update 2,196, just before the explosion. For each input it forks a child, moves the
  items of the blocks *not* chosen out of the course, and calls the scene's per-frame update (the virtual call at
  main+0x178ee68) 2,750 times with nothing drawn, to update 4,946. Deaths are collected in memory and written as one
  JSON line. A child has only the one thread, so the job queues are switched to their own single-thread mode
  (main+0x29df00 / 0x29e0b0). About 3 s of one core per trial; nine at a time gives 1 to 3 trials a second on the
  Mac, against 70 an hour for full runs.
- **How faithful:** of 121 inputs that also have full runs, 118 gave the same Bob-omb deaths to the pixel and 3
  differed late in the run. 2 to 3 in 100 children also crash or hang and are reported as `fail`. One known
  difference from a full run is the gameplay random generator's state (Mario's walking draws from it, and so do the
  items when they appear), which a trial takes from the all-hit boot. A trial name ending `@k` steps that generator
  k times first, to test whether a result depends on it. So a trial win is a candidate: confirm it with a full run
  (`batch.py`), and with a few `@k`.
- `search.py <tag> [jobs] [hours]` drives it through a named pipe: random choices plus one- and two-block changes
  and crosses of the best so far, scored by lit tiles freed. Results: `batch/<tag>.trials.jsonl`; candidates:
  `batch/<tag>.wins.txt`.
- A trial stops early when a Bob-omb dies where its explosion reaches no lit tile (that input cannot win).

### Where a trial's time goes, and why the recomp cannot be the search engine (2026-11-14)

`sample` on three running trial children (1 ms samples, about 4,500 in all): a scene update costs about 0.7 ms.

| Share | What |
|---|---|
| 52% | the area update (main+0xe443c0), of which 40% is the actor list (0xd64080 -> 0xd5f1f0) |
| 14% | 0xda61e0 (-> 0x453280, 0x4531a0, 0x452c40) |
| 7% each | 0x3eb5f0; the job queue run inline (0x29df00) |
| 15% (self time, spread over all of it) | `rt_dispatch`, the recomp's lookup for indirect calls |

Each actor's update is its vtable slot +0x48 (the list calls +0x40, +0x48, +0x58): Bob-omb and Muncher 0x128acc0 (the
enemy base itself), spring 0x13b8430, P-switch 0x13e9040, carrier 0x13da5d0, claw 0x13e7b10, note-block bounce
0x1395510, one-way wall 0x13b1ea0, burner 0x1398670, Mario 0x158a590. Half of an enemy-base update is its collision
query against the course: 0x128acc0 -> 0x1290e30 -> 0x12941e0 -> 0x1079e20 -> 0xe19390 (-> 0xe1cd80, 0xe1ee80,
0xe2d2e0). The actors that matter (Bob-ombs, springs, P-switches, carriers, claws) are about a quarter of a trial, so
skipping everything else could give 2x to 4x and no more. Over 600 distinct game functions showed up in the samples.

So the game's own code tops out near 10 trials a second on this Mac, and more processors would only multiply that by a
small number. 10^8 trials needs a few thousand a second. Nothing here can run on a GPU either: a trial is the whole recompiled game in a
forked process. **The search engine has to be a hand-written simulator of the chamber**, checked against the game.

A trial child that hangs (2 to 3 in 100) is waiting on a guest condition variable that no thread of the child will
signal, reached from the enemy death function: 0x128e8f0 -> 0x1296da0 -> 0x1081e20 -> 0xe65100 -> 0xe65290 ->
0x168a0e0 -> 0x644560 -> ... -> 0x432f780 -> a wait SVC. Failures are random in the input (53 double failures in
83,031, against 33 to 52 expected), so they do not hide a kind of outcome.

### Reference traces for the simulator

`search.Server(tag, jobs, extra={...})` passes extra environment to the game. With `LOCK_TRIAL_TRACE=<folder>` every
trial writes `<folder>/<name>.live`, a `tools/read_live.py` record of every live actor after every update (set
`LOCK_TRIAL_TILES=''` so no trial stops early). `runs/oracle1_trace/` has seven: no blocks, the 20/24 input, three
single blocks, two five-block inputs.

What they show for the no-blocks input: the chamber is 11 moving actors (5 Bob-ombs, 2 claws, the claws' 2 springs,
2 carriers) plus short-lived note-block bounces; the other 35 or so live actors are fixtures (20 one-way walls, 5
burners, the Muncher, the winged hard block, the track P-switch, Mario). One Bob-omb goes through about 90 events in
the 2,700 updates:

- the parachute descent (update 2,259 to about 2,830): a pendulum under the parachute, position not the sum of the
  stored velocity, the same in every trial until something is touched;
- hopping along the note-block floor: lands at fall speed -4, three updates later leaves at +5.51, 64 updates per hop,
  0.5 px a update sideways throughout; turns at walls;
- thrown by a carrier's side: vx -2.93 (or +), vy +2.40; reflected by a wall with about 0.73 of its speed;
- landing on a carrier's top and riding it; bounced by a spring (+5.31); taken and dropped by a claw.

The claws do not stay put: each one's anchor travels the track rectangle while the hand swings, and the springs they
drop bounce in place on a note block until a claw picks them up again.

## The simulator and the search

Built from 2026-11-14 on in `sim/` and run on one graphics card from 2026-11-16 to 2026-12-20. How it was done, in short;
`sim/README.md` ("Method") has the lessons, and `sim/chamber.md` the accuracy round by round.

- **Parts.** Each kind of actor was ported from the game's code on its own (`sim/bob.h`, `item.h`, `claw.h`, `crush.h`,
  `hit.h`, course collision in `solid.h`) and checked against per-update memory dumps of the real game: first one step
  ahead, then free-running. `sim/chamber.h` puts them together with the order of updates and the coins.
- **Accuracy decides everything.** Whole trials agreed with the game on 25 to 37% of inputs at first, and every near-win
  reported then was wrong. Patching rules fitted to traces stalled; reading each function in full and porting it did
  not. From 2026-11-16 on it was right on about 99% of fresh inputs, loose coins included, and on 99.7% in the last check
  on inputs held back for it (2,296 of them, 11 to 16 blocks).
- **The start state was wrong once** (2026-11-24): the reference trials started from a run that had been warped, 106
  draws of the gameplay generator away from what a player's run gives. Every coin input searched before that day had to
  be searched again. On the played route with n blocks hit, the chamber starts at generator state 152 - 4n.
- **Speed** on an RTX 3080 Ti: about 500 trials a second as first built; about 1,000 after tuning; 1,280 by early
  December; 1,700 with the early stop (2026-12-11: a trial ends as soon as the lit tiles left need more explosions than
  there are Bob-ombs left), 1,800 with a few processor cores beside the card. One processor core does 75 to 140.
- **Order.** Inputs are enumerated by number of blocks, each count split by how many of them are springs, so that
  nothing is tried twice and coverage has an exact answer. `split_yield.py` measures which splits are worth the time.
- **Odds.** 1.1 x 10^-9 a trial (0.55 to 1.6), read from the search's own logs of near-wins (`dlog_tally.c`,
  `win_odds.py`). After about 1.4 billion trials without a win the question was whether something shut the last tile
  (23,86) out, or whether the simulator hid wins. Neither: the tile goes with a 0.62% chance whatever the others do,
  and the game gave the simulator's exact result on 2,120 of the 2,193 near-wins played (96.7%; the rest ended lower,
  as the ones picked from a simulator's best must).
- **Near-wins as a check.** Every candidate and many 23-of-24 inputs were played in the game (`check_candidate.py`). The
  first 23/24, `0086090588` on 2026-11-16, was also entered by hand on a real console and gave the same count. That
  showed that title-screen play in the recomp and the real game agree.
- **The wins** came on December 18 and 19: three, about a week after the early stop.

## The last screen (done 2026-11-14, `goal6`, `ending.pad`)

Test copy `goal5` (clear count lowered to 5, `variants/goal5.*`, `title_mod_goal5`) shows the gate turning solid, with
its moving tape, once the count is met. After pipe C the springs throw Mario left over the gate; passing over it at
that height does not finish the course, and he lands on the room floor. Holding RIGHT through the throw drops him in
the pit (lowest x reached 228.45), so he should hold nothing. The floor ends at x 227 and the goal ground starts at
230. The three hidden blocks at (225..227, 3) sit one tile over Mario's head at the floor's right end, so he cannot
jump the pit from there: a jump under them only reveals them (each gives a coin).

What works: walk right and jump under the blocks to reveal all three (the last from the very edge), walk back left
past them, jump up onto them, walk to their right end and jump to the goal ground, then walk right through the gate.
In `goal6` that stopped the clock at 410 and paid out the end-of-course points (the 1-UPs became 1000 to 8000), so
the course counts as cleared in title-screen play; whether the recomp then goes on to a "Course Clear" screen was
not looked at. Walking speed is 1.5 px per update and turning round from a walk takes about 1.2 tiles.

`HAND_GUIDE.md` is the route written for a player, with the block choice still blank.

**Hitting single blocks:** pressing A with Mario's centre up to about 3 px from a block's centre hit that block
alone; nearer than about 2 px to the line between two blocks hit both; in between it depended on his direction of
travel (`align1`: offsets of -7.5 to +3 px while walking right hit one block, +4.5 px hit two).

## The plan as of 2026-11-14

The aim (2026-11-13) was the shortest time to an unlock, and in the end a way a person can play it. Any block set can be entered by hand (see "Inputs"), so a found
set is a human solution; the rest of the route is in `HAND_GUIDE.md`.

Where it stands on 2026-11-14: the lock is understood, a win can be recognised from a 2-second trial, and a win is
about one input in 10^9. What is being tried, cheapest first:

1. **Inputs a maker could repeat by hand.** `batch/struct2.trials.jsonl`: runs of blocks from either end of each row
   and every-other patterns (1,600 inputs; done, best 18/24, no win). `search.py small4 ... enum:4`: every choice of at most four blocks
   (83,031 inputs; done, best 20/24, no win), then `enum5` for exactly five (501,942, running). Neither needs luck if the maker's own choice is that simple, but the needed death
   near (7,96) hardly happens with fewer than three items in the chamber.
2. **Check the emulation on a console.** Everything rests on title-screen play in the recomp matching the real game.
   The cheapest test is the route in `HAND_GUIDE.md` with no blocks hit: the counter should read 5 after the fall, 7
   when the P-switch starts, 8 on coming back out of the green pipe and 13 five seconds later.
3. **A lean simulator.** The recomp spends about 0.8 ms per update on some fifty actors; a hand-written model of
   just the chamber should be a few hundred times faster per core, and a graphics card takes it from there. It has to match the game to the bit, because the chamber is chaotic. What makes that
   practical now is the trial loop as an oracle: `LOCK_TRIAL_TRACE=<folder>` writes every actor after every update of
   any trial, so each piece (carriers, falling and riding items, note blocks, the Bob-omb's walk and parachute,
   springs, claws, crushing) can be ported from the decompiled class and checked against as many runs as wanted.
   Class names and vtables are in "Reading a run". This is days of work, not hours.
4. **More recomp throughput** only matters for step 1-sized questions.

## Reproducing

```bash
python3 -I tools/make_title_mod.py reference/smm2recomp/recomp/private/smm2/extracted/romfs \
    levels/3V8-C74-BMF/course/course_data.bcd extracted/levels/3V8-C74-BMF/title_mod
LOCK_HIDE_TITLE=1 TITLE_MOD=$PWD/extracted/levels/3V8-C74-BMF/title_mod \
    sh recomp/run_course.sh extracted/levels/3V8-C74-BMF/runs/route levels/3V8-C74-BMF/route.pad 5000,5300,5600,5900
```

- `shaft.pad`: enter pipe A, walk the start corridor, drop to row 120, walk left onto (0,119), fall at the explosion.
- `route.pad`: the same, then RIGHT into pipe B at 4,940 and RIGHT into pipe C at 5,320 (`route1`). No blocks hit.
  Take the pipe C step out to watch the chamber to the end (`full1`).
- `hit_example.pad`: three A presses on each corridor pass, then pipe B, then waiting in front of pipe C (`hit1`).

A run lasts as long as its pad (`TRACE_LEN` is the bytes of Mario's object kept per update, not a length). `LOCK_WARP` over a long distance kills Mario in both
areas: the camera stays put and he dies off-screen.

The test copy with the door moved was made with `tools/patch_course.py ... main:75:x=7,y=2` (on top of pipe A). A
door at (4,2), on the start ground, made the game load a blank course instead.

## 2026-12-20: the first wins; `23c0120065` is the one to play by hand (`HAND_GUIDE.md`, `guide_video/`)

Three candidates of the search held in the game: `225882a030`, `198181440c` and `23c0120065`. Which is easiest by
hand was settled with the order and facing tools (`simwork/coord/ord/ordall.c`, `dirall.c`, built with today's
model in `simwork/win/`) and full played runs:

| Input | Upper row blocks | Lower row blocks | Loose coin (generator) | Hit orders that win (simulator, 2,000 random of 86,400) | Full played run |
|---|---|---|---|---|---|
| `23c0120065` | 1, 3, 6, 7, 18 | 2, 12, 13, 14, 15, 19 | none | all 2,000 (one result); all 1,024 facings | clear, plain and scrambled |
| `198181440c` | 3, 4, 11, 15, 17 | 5, 6, 13, 14, 17, 18 | at 3,262, (22,87): same result at 4 of 4 later states | 184 (8 distinct results) | clear, plain order |
| `225882a030` | 5, 6, 14, 16, 18 | 5, 9, 10, 12, 15, 19 | at 3,550: different at all 4 later states | 505 (3 results) | not run: frame-exact |

- `23c0120065` is coin-free: nothing in the run draws from the gameplay generator, so how Mario walks does not
  matter; the order does not matter either (all five Bob-ombs crushed at the flip, 4,930). It is the one to play.
- `225882a030` on the plain route counts only four at the flip; the checker found a fifth death at 5,170 if Mario
  waits in the cell, at one generator state only. Not playable by hand.
- Full played runs (folders in `runs/`, pads in `simwork/win/`):
  - `win_23c0120065_full`: the plain route (green pipe at update 4,940, blue pipe at 5,560, then `ending.pad`'s
    goal room from 5,800). Deaths 5 at 2,197, 9 at 4,930 (five Bob-ombs), 1 at 5,268, 12 at 5,507. The counter
    showed 5, 10, 12 and 24, and the course cleared (the gate passed and the end-of-course points paid out).
  - `v1_23c0120065_full` and `v1b_23c0120065_full`: springs in tile order 6, 4, 10, 9, 21 and P-switches 22, 16,
    15, 18, 17, 5 (`make_pad.build_order`; Mario walks back and forth), green pipe at 5,100 and blue pipe at 5,700.
    The same deaths, the last two 160 updates later (5,428, 5,667). 24/24 and a clear. `check_pad_order.py` on
    `v1b` (items logged): ORDER AS ASKED.
  - `win_198181440c_full`: the plain route. 24/24 and a clear.
- Video: `recomp/record_run.sh` recorded the plain pad in real time (`video/win_23c0120065_raw.mp4`, 123 s, clear).
  `guide_video/make_guide_video.py` lays captions over it: a title card, the two block rows as a diagram whose
  blocks turn green as they are hit, the pad's input, countdowns to the fall and the flip, the goal room's steps, and
  a closing summary. `guide_video/card.swift` draws them, because the Homebrew ffmpeg has no drawtext. The output is
  `video/guide_23c0120065.mp4` (2:10, HEVC). The pad clock stops for part of each pipe trip, and the three pauses
  were read off the recording (1.08 s at the start pipe, 3.12 s in all after the green pipe's trip, 4.20 s after the
  blue pipe). Another recording of the same pad needs no change; a different pad needs them measured again.
- The in-game timer also stands still for about 6 s during the green pipe's trip. That is why the guide now gives
  timer readings (fall at about 465, flip at 420, 24/24 at 415) and not course-clock seconds.
- **It was then cleared by hand on a Switch** with this guide.
