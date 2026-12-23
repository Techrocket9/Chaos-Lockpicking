# N7Q-04Y-GSF: "Magikoopa Mania 3", the millennium lock

## Status

- **Stage:** done (2026-11-12)
- **In one sentence for the player:** Solved and cleared by hand on a Switch: at each bounce you either duck or you do not, in a fixed pattern.
- **Verdict:** opened, in about 10 GPU-hours of search.
- **Running now:** nothing.
- **Next step:** none. The inputs and how to play them are in `solutions/README.md`.

## About the course

The first course studied here (2026-11-10 to 12). Commands run from the repo root; bare file names below (`locksim.py`,
`gpu/`, `solutions/`, `approach_real.pad`, ...) are in this folder, and paths starting with `extracted/`, `tools/`,
`recomp/`, `re/` or `reference/` are from the root. This course keeps the git-ignored places it had before levels got
their own scratch folders: runs in `extracted/runs/<name>`, its title mod in `extracted/title_mod` (pass
`TITLE_MOD=$PWD/extracted/title_mod` to `recomp/run_course.sh` and `recomp/record_run.sh`), the camera-free variant
in `extracted/title_mod_camfree`, and the other `extracted/` names below. Records written before 2026-11-13
(`solutions/SEARCH.md`, `gpu/`, `cue_video/`) name scripts by their old repo-root paths; the root `AGENTS.md` has the
table. `media/` (git-ignored) is for videos of real play.

Course files: `course/course_data.bcd` (as served), `course/course_data.decrypted.bin`, `course/level_info.json`.
Background: a community video on how the lock works (Ceave Gaming, https://www.youtube.com/watch?v=ZmaaBkER7Ik), summarised at
the end.

## Result: the lock opens, by duck-or-not input alone (2026-11-12)

`solutions/` holds two inputs that clear the course in smm2recomp (counter 15/15, Mario takes the door and
the goal pole). Read that folder's README before claiming more than it says. **The duck-or-not input has also been
played by hand on a real Switch**, and it opened the lock there.

- **Hand-playable, found 2026-11-12** (`hand_ducks.txt`, `hand_bounces.txt`, `hand.pad`; run `hand2`): duck or not on
  each of 160 note-block bounces, 60 updates apart, nothing else; 71 normal bounces and 89 ducks, on the real route
  (`approach_real.pad`). Fifteen die with no spare, four of them through the wider kill zone. This is the kind of
  input the video describes and says cannot be found.
- **Frame-exact, found 2026-11-11** (`draws.txt`, `inputs.txt`, `lock_tas.pad`): 104 drawing bounces, 34 ducks, 111
  single-update swim taps, warp-assisted approach; all 16 die.

How they were found, in order: the lean simulator (`locksim.py`, `locksim.c`), the steering search (`locksteer.c`),
the kill-zone and stream-position findings, `make_pad.py`, then for the hand-playable one the GPU search in `gpu/`
(about 10 GPU-hours on an RTX 3080 Ti) and the kill-rule correction its first candidate exposed; each has a section
below. The video's estimate of about 72 bits is wrong for a structural reason, not by brute force: the random stream
is fixed, each Magikoopa carries slow state that can be steered over many cycles, and the last picks can be aimed at
a stretch of the stream where 15 well-spaced hits exist.

## The course data

N7Q-04Y-GSF main area (parsed 2026-11-10): the lock grid is tiles x 51..69, y 1..11. It holds
16 Magikoopas (id 39) on row y=1, 12 bob-ombs (id 15) in the grid plus one at (54,15) under the
on/off block (id 99) at (54,16), 18 Koopas (id 1), P-blocks (id 79), dotted-line blocks (id 100)
and one-way walls (id 67). Mario's note block (id 23) is at (48,0) with a door above it. The clear
condition needs 15 of the 16 Magikoopas. How 12 bob-ombs account for 15 kills is not worked out yet.

## Reaching the lock

- Idle Mario dies within about 100 updates of the start (fire bars) and the title course restarts.
- The lock is not reachable directly: main-area pipe (8,1) leads to the vertical sub-area (pipe (0,10)), which has
  doors (22,9)/(12,6) and (11,20)/(24,6), spikes, fire bars and a second pipe (26,4) back to the main-area pipe (50,1)
  beside the note block. (Scripted since: `approach_real.pad`, and by the hand method `approach_hand.pad`.)

### What the recomp has shown about the lock (2026-11-11, v3.0.3)

Instrumentation lives in `recomp/patches/` (`apply.sh` copies `lockhook.c` into the clone and appends patch entries;
rebuild with the `make ... smm2` line above, about 35 s when only hooks change). It logs every `sead::Random::getU32`
call (`LOCK_RNG_OUT`), each Magikoopa's position per player update (`LOCK_ACT_OUT`), and can move Mario once
(`LOCK_WARP=N:x:y`, test only). Readers: `tools/read_rng.py`, `tools/read_act.py`, `tools/read_trace.py`. `recomp/run_course.sh <name> <pad>` (with
`TITLE_MOD=$PWD/extracted/title_mod`) runs one hidden instance at utility QoS and nice 19; `gen_pad.py <bits> out.pad` makes a pad script; `batch.py` runs
random patterns and keeps summaries in `extracted/batch/`.

- **Run folders named here** (`extracted/runs/<name>`: `v0`, `v1`, `phys1`, `plan1`, `sol1`, `hand1`, `b10106` and others) are
  not in the repository. Tools that read a run (`locksim.py --check`, `tools/read_rng.py`, `tools/read_act.py`) need one made
  first.
- **Approach used so far is partly faked**: `approach_warp.pad` walks into the first pipe for real, then `LOCK_WARP`
  jumps Mario to the far door (11,20) in the sub-area; the door, the exit pipe (25,4) and the arrival in the lock are
  real. Mario must be within a few px of x=416 to enter that pipe. A fully real approach script does not exist yet.
- **The lock has its own generator.** Each area has a `sead::Random`; the main area's starts from the fixed default
  state [1, 0x6C078967, 0x714ACB41, 0x48077044] whatever `SMM2_SEED` is, and nothing drew from it before Mario arrived
  in the lock (update 468 with this approach). The sub-area draws from a different generator object. So the lock's
  evolution should not depend on how the approach is played; not yet tested with a different approach.
- **Bounces**: with this approach the note-block bounces land at pad positions 563 + 60k, ducking or not. A normal
  bounce draws once (call returning to main+0x156e064); holding DOWN through the bounce draws nothing. All-duck run:
  0 bounce draws; no-duck run: one per bounce.
- **Other draw sites on the lock generator** (return addresses): Magikoopa code main+0x1132a30..0x1134d18 (13 sites,
  as in 1.0.0; 0x1134d18 is the initial wait, with the actor in x19), 0x112f2a8 and 0x112ed48 (about one each per
  Magikoopa cycle, probably the magic shot), 0x128712c/0x1287184/0x12871ac (51 draws at arrival, then 3 every 190
  updates), 0x113326c (only during the end event).
- **Timeline**: the end event (P-switch, bob-ombs, Koopas gone) starts near update 10110, about 160 bounces after
  arrival. No-duck run: 0 of 16 Magikoopas die. All-duck run: 1 dies (at update 10243).
- **Speed**: about 99 updates/s per instance with `RECOMP_NO_DISPLAY_PACE=1`, using more than one core; a full lock
  run is about 2 minutes. 8 instances at normal priority pushed the load average to 45 and locked up the Mac: keep
  concurrency low and priority down. At `taskpolicy -b` one instance is about 3x slower.
- Player and actor positions are floats at +0x230/+0x234 in 3.0.3.

## Lean simulator (`locksim.py`)

`locksim.py` (reference, documented) and `locksim.c` (fast; `cc -O2 -ffp-contract=off -o extracted/locksim levels/N7Q-04Y-GSF/locksim.c`,
then `extracted/locksim state <bits>` or `mc <count> <seed>`) model the lock with no game code: the area's
xorshift128 stream and 16 Magikoopa timers.
`.venv/bin/python -I levels/N7Q-04Y-GSF/locksim.py --check <run>` compares it with `extracted/runs/<run>/rng.bin`; on 2026-11-11 it matched
two full recomp runs (no-duck `v0`, random pattern `v1`) draw for draw, update number and value, up to update 10090
(about 8,500 draws each). `re/decomp303.sh 0xADDR` decompiles v3.0.3 functions (project `extracted/ghidra_quick303`).

What the model is (all v3.0.3, times are pad positions of `approach_warp.pad`, arrival at 468):

- **The stream is fixed.** The generator starts from the default state, so every run reads the same sequence of
  values; the only thing input changes is which reader gets which value. A no-duck bounce discards one value.
- **Draw order inside an update**: the bounce (updates 563 + 60k), then 3 draws by some other actor on updates
  615 + 190k (site main+0x128712c), then Magikoopas 15 down to 0. On the arrival update the order is Magikoopa 0..15
  (5 draws each: 3 at 0x128712c, initial k = int(f*9), attack wait) and then 105 draws by other actors.
- **Magikoopa cycle** (state functions: hidden 0x11328c0/0x1132a50, attack 0x1133370/0x1133530/0x1133c10, vanish
  0x1133d40/0x1133de0; attack sub-states in 0x112eb10):
  attack wait draw f -> shot after int(50+30f) updates (+11 if standing in rows 1-2, which are under water; +98 on the
  first cycle) -> shot-angle draw -> 30 updates (46 under water) -> draw f -> int(30+30f)+1 -> pick a target (4 draws)
  -> 10 -> hidden-timer draw v -> 60+(v>>28)-1 -> teleport to the picked target, pick again (4 draws, this pick is
  overwritten before use) -> 10 -> attack wait draw.
- **Target pick**: x = 944 + (+-16k) + (+-8) + (8f-4), y0 = 108 + (160f-80); k counts 0..9 and advances on every
  pick. (944, 108) is the same for all 16 (the camera centre). The Magikoopa lands at (x, highest floor <= y0);
  floors are the 11 row tops (16 per row, 0.05 lower on rows 2, 3, 9, 10). The only rejection ever seen is x < 816
  (left of the grid): then the game re-picks (4 draws each, up to 7 times). Mario's position never mattered.
- In the game a Magikoopa that lands within 6 px of a tile edge next to something solid is nudged to 6 px from that
  edge; the model does not do this (it does not feed back into the draws).
- **End event**: at update 10105 in every run so far, whatever the input. Bounces 0..159 come before it; the last
  one or two cannot change final positions (a pick takes at least 69 updates to become a teleport).
- **What kills a Magikoopa** (worked out 2026-11-11 from runs with Koopas and bob-ombs logged, `LOCK_ACT_OUT` now
  lists them after the 16 Magikoopas): P-blocks turn solid on update 10103, dotted-line blocks on 10105. Eleven
  bob-ombs walk into dotted-block cells early and stay there: (53,2) (58,4) (67,5) (55,7) (62,7) (59,8) (65,8) (51,9)
  (53,10) (59,10) (64,10). A Magikoopa dies on 10105 if it stands in one of those cells and is in its attack state
  (visible). Hidden ones survive; one that became visible on 10104 survived; one in a dotted cell without a bob-omb,
  (62,3), survived. A twelfth bob-omb keeps walking on row 3 and its position differed between runs; it is ignored.
  `locksim.c` scores this (`kill_cell`) and predicted the dead Magikoopas exactly in three logged runs (3, 1, 0 dead).
- **Odds**: over 100,000 random duck patterns the model gives 0.80 Magikoopas in kill position on average (5.0% each),
  best 6. Fifteen of sixteen is about 5e-19 per random pattern (about 2^61 patterns).
- Per-pick odds depend on k (the pick's column step): k=0 gives 15%, k=6 10%, k=1 or 5 7.5%, k=2 none.

### Mario's side (swim-timed bounces, run `phys1`)

- The bounce draw is a random pose pick (main+0x156e010, a 1-in-3 choice). It happens one update after Mario lands
  on the note block un-ducked, or one to two updates after A is pressed as he touches it (then he jumps off without
  the block's 13-update dip).
- A press of A mid-fall changes when the next landing comes. Landing gaps of 57 to 266 updates were seen, 48 with
  the timed jump; a plain bounce is 60. No other draw site appeared on the lock's generator with A presses.
- `locksim.py --check-free phys1` matches that run draw for draw, so the model holds for any bounce timing: the only
  input that matters is the list of updates on which a bounce draws.
- Mario is shut in a 3x2 cell (tiles 48..50, rows 1..2) with the door (48,1), whose partner is at (95,4) by the goal.
- **The door is a one-way exit and unloads the lock** (run `door1`, 2026-11-11): holding UP while bouncing enters it
  (under water no footing is needed). Mario comes out at x=1528 in front of the goal, whose pole stays disabled
  (0/15). All 16 Magikoopas were destroyed on the update he arrived (their memory was reused), and the lock's
  generator made no draw at all from update 1400 to 4200. The far door hangs one tile above the ground; UP while
  standing under it did nothing (jumping into it was not tried). So there is no shortcut through the door.

### Tree search (`locksearch.c`)

`cc -O2 -ffp-contract=off -o extracted/locksearch levels/N7Q-04Y-GSF/locksearch.c`, then `extracted/locksearch <start update> <max nodes> [gap]`.
Depth-first over every schedule of bounce draws from an all-duck prefix, re-simulating only what a changed draw
affects and dropping a branch once two Magikoopas are known to miss. Benchmark 2026-11-11 (one core, nice 19, start
9000, gap 57): 55 million nodes per second; of 3e8 nodes, 2.1 million branches got one good late pick, 169,000 two,
6,189 three, 238 four. **That first extrapolation (3 to 35 core-years) was too optimistic**; two calibrations on 2026-11-11 replace it
(all with start 9550, gap 57, random duck prefixes, 20 million nodes per prefix, about 45 million nodes/s per core;
outputs in `extracted/calib/`). A "winner" is a prefix under which the walk found at least one solution.

| Calibration | Setting | Nodes | Winners | Winners per node |
|---|---|---|---|---|
| Pretend extra kill cells (`[cells] [cell seed]`), need 15 | 75 cells, 24.6% per Magikoopa | 2.0e10 | 16 | 8e-10 |
| | 66 cells, 20.5% | 1.0e11 | 22 | 2.2e-10 |
| | 60 cells, 17.8% | 1.16e11 | 5 | 4.3e-11 |
| | 48 cells (14.1%) and 38 cells (11.5%) | 2.0e10 each | 0 | |
| Real 11 cells (4.7%), need fewer (`[need]`) | need 5 | 3e9 | 135 of 150 prefixes | |
| | need 6 | 1.5e10 | 424 of 750 | |
| | need 7 | 2.0e10 | 204 of 1000 | |
| | need 8 | 2.0e10 | 36 of 1000 | |

Both curves steepen as the task gets harder. Cells: the cost grows like the 7th power of the odds between 24.6% and
20.5% and about the 11th between 20.5% and 17.8%; the real 4.7% is a further factor 3.8 down. Need: each extra kill
costs 2.8x (5 to 6), 3.7x (6 to 7), 6.2x (7 to 8), and seven more are needed. Carrying the last observed factors
forward gives roughly 5e16 to 4e17 nodes (30 to 250 core-years) as a floor; if the factors keep growing toward the
no-search limit it is 1e19 to 1e20 nodes (thousands of core-years or more). So this algorithm cannot open the lock
with any compute it would be sensible to rent.

Not tried: a GPU version, or choosing prefixes whose Magikoopas have favourable k.

### Steering attack (`locksteer.c`, `make_pad.py`), 2026-11-11

The plain tree search treats every pick as a 5% chance. Three slow variables turn out to be steerable over the whole
run, and steering them first changes the odds by many orders of magnitude:

- **Counter track.** A pick with k = 0 can only land in column 58 or 59, which hold three bob-omb cells: about 15% on
  average, against 0% for k = 2. k for the picks that are used advances by 2 per cycle (the pick made right after a
  teleport is thrown away), so the sequence is 0, 2, 4, 6, 8 and repeats; a k = 8 pick is rejected about 27% of the
  time (target left of the grid), which knocks the Magikoopa off the track.
- **Timing.** A Magikoopa must be in its attack state at update 10105, which means its last pick falls in roughly
  9880..10013. Each cycle's length varies by about 13 updates (one sigma), so over 40 cycles the cycle on which k = 0
  can be moved into that window.
- **Stream position.** The stream is fixed, so the share of k = 0 picks that hit depends on which stretch the final
  picks read: about 10-13% near index 8040, 19% near 8160, 20-22% near 8330..8440. Bounce draws and the choice of
  track move the position.

`locksteer` stage 1 is a beam search over bounce-draw schedules (one stage per 48 updates, children = where the next
draw goes) scored by `score()`; with 100,000 states it lines all 16 Magikoopas up on the k = 0 track with good timing
and puts the final picks near index 8180 in under three minutes. Stage 2 walks every schedule of the last 600-700
updates from those states. Measured in stage 2: 24-29% of final picks hit (10% before the stream-position term), and
branches reach 8 of 16 locked within minutes. Schedules that differ only around draws whose values are never used
(shot angles, the post-teleport pick, the periodic three) are treated as one.

`make_pad.py out.pad <updates...>` turns a schedule into button presses: a chain of note-block contacts, each drawing
(nothing held) or ducked (DOWN from 4 before to 12 after contact), with at most one 1-update A press per interval to
set the gap to the next contact (table `GAP`, measured in runs `cal1`/`cal2`: gaps 57..90 except 63, 68, 72, 74, 83,
88; a plain bounce is 60; the draw comes 7 updates after contact). A button on script position i reaches the game on
update i + 1. Checked in the game with a steered 137-draw schedule (run `plan1`): every bounce draw fell on the planned
update and `locksim.py --check-free plan1` matched all 8,322 draws.

### Kill zone, duplicates and the current search (2026-11-11, later)

- **The kill zone is wider than the bob-omb's own cell.** `locksim.py --skips <updates>` lists who the model says dies;
  for the 137-draw test schedule (run `plan1`) it said 5 and the game killed 8. Over every logged run (110 distinct
  visible-or-not Magikoopas, 17 deaths): same row as a parked bob-omb and within about 2 px of it, 13 of 13 visible
  ones died; in the neighbouring cell at 12.2, 12.9 and 13.3 px from the bob-omb's centre they died, at 14.9, 16.8 and
  19.4 px they lived; two in dotted cell (59,4), beside the bob-omb in (58,4), died (13.3 and 15.6 px); one in dotted
  cell (55,8), directly above the bob-omb in (55,7), died; all eight seen one row above or below a bob-omb in a
  P-block cell lived; one in dotted cell (62,3), with no bob-omb near, lived. So the cause is contact with the
  bob-omb (or being pushed into it when a dotted block solidifies), not the cell. `KILL_EXT` in `locksim.c`
  (`LOCK_KILL_EXT=1` for `locksteer`) uses: own cell, or same row within 13 px, or cells (59,4) and (55,8).
  A hidden Magikoopa never died, and one that became visible on 10104 did not.
- **A Magikoopa that starts to vanish on the event update survives** (run `hand1`, 2026-11-12): Magikoopa 6 stood in
  bob-omb cell (59,10) with four others that died, but its next pick (phase PREPICK, the start of the vanish) was due
  on update 10105 itself, and it lived. One with the pick due on 10107 died in the same run; one in phase SHOT with
  its shot due on 10105 died (run `sol1`). One with the pick due on 10106 died (run `b10106`, Magikoopa 8 in cell
  (59,10); the input is `gpu/results/boundary_10106_test.txt`, 14/15 in the game as the model said, with all four of
  its wider-zone kills). So the boundary is exact: `locksim.py`, `locksim.c` and `locksteer.c` exclude PREPICK with
  next <= EVENT and nothing later.
- **Functional duplicates.** Most schedules that look different lead to states that differ only in things that can
  no longer matter (exactly where a Magikoopa stands, the value of a pick that was not rejected). `locksteer` hashes
  the part of the state that matters (`state_key`) and walks each such state once in stage 2, and keeps each once per
  beam stage. On one test the same 30,000 hand-over states were exhausted in 1.65 million nodes instead of 346 million.
- **Stream position matters at the level of a few indices.** With the steering target (`LOCK_TARGET_N`) at 8160 the
  final picks read around index 8166 and 21% hit; at 8172-8174 they read around 8173 and 27% hit (strict rule);
  at 8188 it drops to 16%.
- **Calibration of the whole pipeline** (one round = beam of 30,000 to update 9500 plus stage 2, about 4e8 nodes):
  with pretend extra kill cells giving a 44.9% hit rate, 50 and 75 hand-over states per round led to a solution; at
  31.3%, none in two rounds; the count scales roughly with the 15th power of the hit rate, which puts the real
  strict rule (27%) at about one solution per 30 or more rounds and the wider rule (29-31%) at one per 5 to 25.
  Earlier estimates in this file made from "branches with N locked" counts were too optimistic: those counts
  include many related branches.
- **Where it runs.** `extracted/locksteer` loops on the Mac (`extracted/steer/loop3/`), and 32 below-normal-priority
  processes loop on a Windows PC. Create `stop.flag` in each folder and kill `locksteer` to stop them.

### How the solution was finally found (2026-11-11, evening)

- **Not every stretch of the stream can host 15 hits.** The final picks read increasing stream indices 4 to about 25
  apart. A stand-in model (16 picks, gaps drawn from the measured distribution, exact dynamic programme;
  scratch program `capacity.c`, not kept) gives the chance that 15 of 16 hit as a function of where the first pick
  starts: about 2e-11 near index 8164 (where the search had been aiming, and where hundreds of rounds found nothing
  beyond 11 locked), 9e-10 near 8079, 1e-9 to 2.5e-9 near 8316..8395 (not reachable). Good positions near 8160..8200
  are bunched, so the average hit rate there (27%) was misleading.
- Aiming at 8091 (`LOCK_TARGET_N=8091`, rho 0.0060, `LOCK_KILL_EXT=1`, beam 30,000, hand-over 9500) the first final
  pick starts around 8080..8100; one test round reached 13 locked, and 8 rounds on the PC produced 5 solutions (two
  distinct), each 15 kills with 12 in a bob-omb's own cell.
- `make_pad.py --shift=N` arrives N updates later; the shifted run cleared too, so the lock is relative to arrival.
- The CPU search ran as up to 9 low-priority processes on the Mac and 32 on the PC; both are stopped.

### Hand-playable (duck-only) search, state on 2026-11-11 night

- The aim is an input a person can enter: plain bounces 60 updates apart, duck or not. `LOCK_DUCK_ONLY=1` in
  `locksteer` restricts bounce draws to updates 563 + 60k.
- **Duck timing, measured (run `duckwin`):** the draw is suppressed if DOWN is held on any one update from contact to
  contact+6. Held only before contact, or only from contact+7 on, the bounce draws. So a duck needs DOWN down during
  the 7 updates the block dips, and a normal bounce needs it up for those 7; the other 53 updates are free.
- Duck-only steering works (400,000 states: best score about -26.6, about 33,000 states within 3 of it at update
  9500), but only about 2,000 branches per round reach the final picks with hand-over at 9500, against 16 million for
  timed bounces. A later hand-over (9860, 9920) was being tested and was stopped unfinished.
- The CPU duck-only loops are no longer running: the Mac ones (`extracted/steer/duck1/`, 144 rounds, nothing) were
  stopped, and the PC ones died when the PC hard-rebooted under 28 CPU processes plus the GPU at full load. Don't
  load the PC's CPU fully alongside the GPU.
- **GPU duck-only search** (another session's work in `gpu/`, uncommitted; its `README.md` and
  `results/estimate_inputs.md` are the record). State on 2026-11-12:
  - 256 parts of one 40-million-state population (target 8091, 47 s per part) gave five distinct inputs that kill 14
    of 16 and none with 15. Every listed 14-kill input replays as 14 in `locksim.py --skips`.
  - A looser-rule diagnostic on 16 parts counted distinct endings by kills: 12: 2,108; 13: 140; 14: 3; 15: 0. So a 15
    is about 1 in 50 to 1 in 90 as common as a 14, not the 1 in 17 that independent picks at 30% would give.
  - The search's rule that dropped a state once more than two Magikoopas had ever been off schedule was discarding
    most 14-kill endings (Magikoopas recover). With that limit at 4 the yield of 14-kill endings was about ten times
    higher on the same parts (3 in 16 parts against 5 in 256; three events only).
  - Estimate with the looser limit: 4 to 7 GPU-hours to one solution, honest range 1.5 to 30. With the old rule: 34
    to 60.
  - **First GPU candidate failed in the game** (found 04:55 on 2026-11-12 after about 2.8 GPU-hours with the looser
    limit; 70 normal bounces, 90 ducks; in `gpu/solutions.txt`): the model said 15, the game's counter read 14/15
    (run `hand1`: all 70 bounce draws on the planned updates, 8,282 draws matched). The cause is the vanish rule in
    "Kill zone" above, since fixed in the models. All three of its wider-zone kills did happen, including one at
    14.9 px in dotted cell (59,4). The GPU session was asked to patch its model and resume.
  - **State at 11:20 on 2026-11-12:** two populations searched (8.7 GPU-hours), no 15; a wider run (split at bounce
    110) is on the PC until about 18:30. The second population mostly re-found the first one's inputs.
  - **Replay of every recorded 14-kill input (2026-11-12, `gpu/analyze.cpp` over the `q_*` files):** 110 distinct
    duck strings are only 45 distinct endings; the others differ at bounces 158 and 159 only, which cannot matter.
    Those are only the printed ones (the long runs listed their first 40 states). The GPU session's own total,
    recounted the same way, is about 105 real endings (its earlier "about 130" was already half collapsed), so
    seeing no 15 has a 12 to 31% chance at one 15 per 50 to 90 14s. Of the 188 survivors in 94 replays:
    60% were visible with k = 0 and simply read a bad stream index, 22% had picked too early and were hidden again
    at the event (final pick at 9846..9881; those that died picked at 9853..10014), 17% were off the k = 0 track.
    Six endings had 15 or 16 of 16 final picks hit and still gave 14 kills through early vanishing. A pick at T is
    certain to be visible at 10105 only for T in 9915..10016. Every 14-kill ending uses the same good stream
    indices between 8076 and 8228 (8087, 8098, 8103, 8109, 8117, 8122..8128, 8138..8140, 8148, 8153, 8158, 8162,
    8166, 8173..8176, 8189..8192, 8201..8214, 8219), so the end game is a fixed ladder, not a fresh lottery.
  - The too-early-pick finding was tested on the GPU (12:16): moving the early edge of the score's free pick window
    from 9905 to 9915 gave about a quarter more 13-kill endings, half of them new; the search was switched to it.
- **Last-lap analysis (`lastlap.c`, 2026-11-12).** `cc -O2 -ffp-contract=off -o extracted/lastlap levels/N7Q-04Y-GSF/lastlap.c`; its
  header lists the modes. It takes real duck strings ("bases"), runs each to update T (default 9600, `LASTLAP_T`),
  walks every ending from there and counts kills with the extended rule; variants move Magikoopas' timers or the
  stream position at T. Bases were the 46 distinct endings then printed in `gpu/results` (44 kill 14, 2 kill 13).
  - A real 14 is an isolated point: moving all 16 timers by up to 2 updates at 9600 gives the same distribution as
    any other state (mean 3 kills, none above 11 in 4.7 million endings).
  - Odds around those states (timers within 6 at 9600, all 256 endings): 13.7 of 16 visible and hittable at the event
    on average, all 16 in 6% of endings; a visible k = 0 pick hits 21 to 27% of the time at every stream alignment
    tried and a k = 1 pick 16%. P(at least 10 kills) = 2.1e-5, 11: 1.6e-6, 12: 1.1e-7 (three `subset` runs agree up
    to there; above 12 that mode is unreliable because high-kill endings are isolated and the walk gets stuck).
  - **A 15 is about 1 in 72 as common as a 14, 95% range 1 in 40 to 1 in 200** (mode `balance` on the 44 real 14s,
    pooled over T = 9800, 9850, 9900, 9940; 3 of the 44 carry 65% of it). The method counts moves of one or two timers
    by 1..8 updates that turn a 14 into a 15 and the reverse moves; it reproduced direct counts for 10, 11 and 12
    kills at T = 9600, 9850 and 9940 (1 in 13.8 against 13.9, 6.3 against 6.3, 8.0 against 8.3, 2.1 against 2.1,
    3.6 against 3.6). It agrees with the GPU session's 1 in 50 to 90 from counts.
  - 13 of the 44 real 14-kill endings are one single-timer shift of at most 8 updates away from a 15-kill state.
    Those states are not inputs: a bounce moves the stream for every Magikoopa at once, never one timer.
  - `extracted/lastlap ladder 8070 8232` prints, for each stream index, whether a pick starting there is a kill for
    each counter value. In the stretch the final picks read, k = 0 has about 22 usable indices at least 4 apart.
  - `jitter`, `nudge` and `pairs` print one line per ending with at least `LASTLAP_WIN` kills. With a late T that is
    most endings (one run wrote 133 GB to the scratch folder); output is now capped at `LASTLAP_MAXPRINT` lines.
  - **Second GPU candidate cleared the course** (found 12:38 on 2026-11-12 in a timing-window test run, `q_ab_e35`
    part 8, window 9935..9995; run `hand2`): counter 15/15, all 71 bounce draws on the planned updates, 8,273 draws
    matched, the fifteen predicted Magikoopas dead. New wider-zone deaths seen: 16.8 px from the bob-omb in dotted
    cell (59,4) (farthest before: 15.6), 12.1 px beside the bob-omb in (53,2) in cell (54,2), and one visible only
    since 10091. The first final pick starts at stream index 8081. The GPU search is stopped; the PC is idle.
    About 10 GPU-hours came before it, and about 105 real 14-kill endings had been counted by 11:36; that is in
    line with the 1-in-72 estimate.
  - **Recording and guide.** `extracted/video/lock_hand_playable.mp4`: that pad recorded in real time by
    `recomp/record_run.sh` (1080p60, 195 s, game audio, title overlay hidden); it shows 15/15 and the pole grab too.
    `extracted/guide/magikoopa-lock-hand-guide.html` is the guide for playing it by hand (one self-contained file:
    a 160-cell score sheet, the same input as run lengths, screenshots, what is and is not verified). Build it with
    `python3 -I levels/N7Q-04Y-GSF/make_hand_guide.py levels/N7Q-04Y-GSF/solutions/hand_ducks.txt extracted/guide/img <out.html>`; the ten
    JPEGs in `extracted/guide/img` are frames of the recording. Its look follows Hallmark's arcade theme
    (`reference/hallmark_src`, tokens only, system fonts, no script run). The older `magikoopa-lock-guide.html` there
    is for the frame-exact input.
  - **Cue videos (`cue_video/`, built 2026-11-12 by a helper agent, checked afterwards).** `sh levels/N7Q-04Y-GSF/cue_video/build.sh`
    (about 8 minutes, its README has the details) makes, in `extracted/video/`: `lock_hand_follow_along.mp4` (the
    recording with a voice saying "Down" / "Release" at each of the 69 changes, a tick on every landing, the sheet and
    a scrolling lane drawn over it), `lock_hand_play_along.mp4` and `.m4a` (for use at a console: a hold screen, then
    the lock at an even 60 updates a second with no game sound; press play as Mario first lands, it allows for a
    press 0.3 s late and tolerates 0.34 s either side of that), four voice audition clips, and
    `lock_hand_follow_along_cues.txt` (every landing's frame and every word's time).
    - In the recording, landing k (first is 1) is the frame showing trace record 1015 + 60(k-1): frame 1271 for
      landing 1, then 60 frames apart except after landings 30, 59, 126 and 149, where the recorder repeated 4, 3, 1
      and 2 frames. Found two ways (recorder timing, and the note block's 18 px dip in the picture) that agree on
      all 160.
    - A word's sound starts 0.25 s after the landing before the change, so a hand that reacts in 0.2 to 0.4 s moves
      0.33 s after that landing's 7-update window and 0.35 s before the next. Tick: G5 for a bounce, G4 for a duck.
      Voice: macOS `say`, Daniel, 155 words a minute (`VOICE=<name>` picks another).
    - Checked independently of the agent's own `verify.py`: the trace has y = 16.0 on all 160 landing records and a
      button held through contact..contact+6 exactly on the ducks; frames around ten landings (hitches included)
      show Mario on the resting block and the lane's box lit on the landing frame; in the decoded sound of all three
      files the tick pitch is right on every landing, the tick's band energy rises on the landing frame, and the
      word after each landing (matched against freshly made `say` clips) is the right one on 69 of 69 with none
      elsewhere; loudness -18.0 LUFS, peak -2.5 dBTP.
    - Not verified: nobody has listened to it (voice character and mix were judged by measurement only) and nobody
      has played along. The play-along assumes exactly 60 updates a second on the console.
  - For a person: after the last pipe press nothing (the pad holds no button from the pipe to the first landing, 88
    updates after arrival); bounce 160 is free, every other bounce matters.
- `make_duck_pad.py <out.pad> <ducks>` builds a hand-playable pad on `approach_real.pad`: one character per bounce
  (1 = duck), DOWN held for the whole bounce on ducks, no swim presses; `--table` writes a per-bounce list. Bounce
  landings are at 1015 + 60k on the real route (draw 7 later); the event is update 10564 there.
- Stopped unfinished: a helper that was scripting a real route through the fire
  bars, removing the title overlay and setting up realtime capture. Check `approach_real.pad`, `recomp/record_run.sh` and
  `recomp/patches/` for partial work before redoing it.

### Real route, no overlay, realtime recording (2026-11-11, late; done by a helper agent, spot-checked)

- **`approach_real.pad`**: Mario reaches the lock with no memory edit (first pipe, up the sub-area by way of two hidden
  blocks and a cloud block, a falling lift between two spike columns to the door, then the exit pipe). Arrival update
  **927**, first note-block contact 1015 (= arrival + 88); three runs byte-identical (`apr_1..3`). The other door pair
  is a trap. The lift landing is tight (x within 183.9..184.1; the pad lands at 184.07). The route collects 2 coins.
  So everything in the lock is 459 updates later than with `approach_warp.pad` (arrival 468).
- With the timed solution moved 459 later the course clears on the real route (`real_full0`, `real_full_hide`: 16 of
  16 dead). `make_pad.py --shift` assumes the warp approach's ending, so it needs adapting to build that pad directly.
- **`LOCK_HIDE_TITLE=1`** hides the title logo, "Press L + R", copyright and version (`recomp/patches/titlehide.c`,
  wired in by `apply.sh` through the title-letters mod). A run with it is byte-identical in `trace.bin` and `act.bin`
  to one without. Real course-play mode was not attempted (no direct boot, no save in the recomp's data folder).
- `recomp/run_course.sh` now sets `RECOMP_NO_UPDATE_CHECK=1` (the recomp otherwise asks GitHub for its newest release at start
  and draws a notice over the game).
- **`recomp/record_run.sh <pad> <out.mp4>`** records one visible, normal-speed game window (only that window, by
  ScreenCaptureKit; `recomp/record_tools/`) to 1080p 60 fps H.264 with the game's own audio (`LARECOMP_AUDIO_WAV`). It needs
  the Screen Recording permission for the launching app (already granted to the Claude app). Recorded:
  `extracted/video/lock_real_route_full.mp4` (203 s, the timed solution on the real route, no overlay).
  The helper's first recorder version captured a screen region and so recorded another application's window; those
  test files were deleted and the recorder now captures the game window only.

### The blind room: the sub-area's hidden top row (measured 2026-11-12)

`extracted/guide/magikoopa-lock-blind-room.html` (built by `make_room_guide.py`) is the guide for a person; this is
the record behind it. `approach_hand.pad` is the scripted version of the hand method below at an unhurried pace: it
reaches the lock (arrival on update 1364) on the real course with no memory edit.

- **Layout.** The sub-area is 48 x 28 tiles, two screens each way, split by a full-height wall at x=23 and a full
  floor at row 8. The upper-left room is where the first pipe comes out, (0,10). Its top row, y=22: cloud (0), ground
  (1..6), clouds (7..9), a three-tile blue lift (10..12), clouds (13..21), a spike (22). Under the lift's middle: door
  (11,20) on a single ground tile (11,19), spikes at (10,20) (10,21) (12,20) (12,21), and a big lava bubble (id 60,
  2x2) on a one-piece track that bobs over the left spike column with a period of 84 updates. Hidden blocks (0,14)
  and (0,18) are the way up. Door (22,9) leads to (12,6), which is over lava. The right half above row 8 holds only
  block art that is never seen.
- **The camera never follows Mario up** (the sub-area header has autoscroll=1, byte 0x2E0E1 of the decrypted course):
  the screen shows world y 129..345, so the top row (y 352..368) and Mario on it are out of sight. A diagnostic copy
  with that byte set to 0 (`extracted/variants/camera_free.*`, title mod `extracted/title_mod_camfree`, use
  `TITLE_MOD=` with `recomp/run_course.sh`) scrolls up and gives real screenshots of the row; the run itself is unchanged.
- **The slot is 16 px and small Mario is 15.8 px wide** (an earlier helper's figure, now tested by moving Mario on the
  lift with `LOCK_WARP`): x must be inside 183.9..184.1. 183.8 and 184.3 die; anything up to about 3 px off is pushed
  flush against the spike and dies, more than that lands on the spike. The lift reaches the spike tops about 23
  updates after Mario first touches it, so he cannot walk onto it and stop in time.
- **NSMBU ground and air numbers** (from traces): walk +0.1 per update for 6 updates, then +0.03 to a cap of 1.5;
  standing friction 0.05, crouching 0.06; air +0.08 for 7 updates then +0.03 to 1.5, -0.09 against the motion,
  constant with no direction held. A full jump is 53 updates in the air and 67.58 px high; a spin jump 40 updates.
- **Fixed-distance moves.** Crouching ignores left and right. Hold DOWN, then a direction, then press and hold a
  jump button and keep DOWN held: from rest this always travels 76.48 px (A or B), 58.48 (spin, R), 132.512 (A with
  Y), 92.006 (spin with Y), and ends crouched at rest. The left edge of the room is an exact x = 8.00. No
  combination of these from the wall lands in the slot's window (3 spins are 0.56 short; searched to 12 moves).
- **One-press final jump.** From rest at x = 107.52 (jump) or 125.52 (spin) on the left, or 260.48 / 242.48 on the
  right jumping left, that move lands on the lift and slides to 184.00 just as the lift reaches the spikes; all four
  reach the door. The standing spot has about 0.14 px of room. From the left it fails when the lava bubble is at the
  top of its travel as the jump is pressed (3 of 25 moments tried, 84 updates apart; the neighbours 12 updates either
  side pass). From the right it passed at all 14 moments over a cycle.
- **The hand method** (run `handroute`): against the wall on the top-left cloud; spin move right twice (x = 124.96);
  release RIGHT then DOWN; LEFT for exactly 16 updates then nothing (x = 107.56), or LEFT and DOWN added 17 updates
  later (107.53); DOWN, then RIGHT; press A with the bubble low; release RIGHT, then DOWN; UP. One update either way
  on the timed walk (15, 17 standing; 16, 18 crouched) dies. Everything else is free of timing.
- The jump up from the upper hidden block lands at x = 8.00 only if Mario starts flush with the wall. Started 0.1 to
  4 px out he is pushed clear of brick (1,22)'s corner and lands at 8.10 (from 6 px out he bonks and falls back), so the
  hand method holds LEFT for a moment at the top first. A crouched R press is a true spin jump (same arc as standing;
  it works with the jump button still held; a tap instead of a hold travels 34 px, not 58.48).
- **Playing it by hand in the recomp:** `sh levels/N7Q-04Y-GSF/play_room.sh [unlocked]` (visible window, sound, keyboard or controller;
  `unlocked` uses the camera-free copy). It turns on the recomp's quick-retry mod (`RECOMP_QUICK_RETRY=1`, a death
  restarts in about 2 s), skips the boot intro (`LOCK_SKIP_INTRO=1`) and logs every update's buttons and position to
  `extracted/keylog.txt` (`LOCK_KEYLOG`; `tools/read_keylog.py` lists the button changes of an attempt). The log has d-pad
  and keyboard directions; a controller's stick directions may not appear in it.
- Tried and not useful: a crouch-jump with RIGHT held from the upper hidden block bonks on the ground row and falls
  to the floor; two web searches by helper agents found no write-up of this room and no documented alignment tricks.
- Not done: nobody has played it by hand, and the right-side spots have no hand route yet (a jump from the left
  clouds lands on the lift; only a run-jump from x of about 140 clears it).

### The goal screen (checked 2026-11-11 from the course data, traces and the recording)

- Everything the course places right of the lock (x >= 72): the far door (95,4), drawn over the castle's doorway; three
  1-UP mushrooms (id 33) on the ground at (90..92,3); three cloud blocks at (90,5) (90,8) (90,11); nine dotted-line
  blocks at rows 9..13 that form a smiling face once the switch makes them solid. No enemy, spike or hidden block.
- The pole (x=1416) is **left** of the castle, so Mario reaches it from behind: walking left he stops against the
  pole's base block at about x=1432 and has to jump to touch the pole. Left of the base is open water (not poison).
- The three mushrooms walk to Mario at the door and give three 1-UPs (seen in the recording). Not harmful.
- Nothing in Mario's cell (tiles 48..50, rows 1..2) changes at the event; the nearest P-block column is x=51.
- Timer in the recorded real-route run (arrival 15.5 s after the start): about 129 at the event, 120 at the pole. So
  a slower approach has roughly two minutes of slack. Read off title-screen play, not Course World play.
- The one real trap is before the event: UP while bouncing takes the door at any time, and before 15/15 that is a
  dead end (run `door1`).

## Background: how N7Q-04Y-GSF's lock works

Summary of the video named at the top (the video calls the level "Magikoopa Madness 3"; its in-game title is "Magikoopa Mania 3"):

- The game's RNG is deterministic: identical inputs give identical random events.
- In the NSMBU style only, a normal bounce off a bumper or note block advances the RNG by one step, and a bounce while crouching doesn't. The level is underwater, so other player inputs don't touch the RNG.
- Mario bounces on a note block 162 times before a timer runs out, and each bounce is crouch or no crouch. That makes a 162-bit input.
- Magikoopas take RNG values to decide where to teleport, so their final positions depend on the whole input sequence and not just the RNG step count.
- When the timer fires, an on/off switch sets off bob-ombs. Only Magikoopas standing exactly on bob-omb tiles die, and the clear condition needs all 15 defeated.
- The video's estimate: 15 Magikoopas on a 19 × 11 grid gives C(207, 15) ≈ 2.9 × 10²² outcomes, about 72 bits, which would take ~800+ years to brute force at 10¹² simulations per second. It argues the real number is higher because some Magikoopas are mid-teleport at the end.
- References from the video: psycrow's write-up on Mario Maker encryption (https://pastebin.com/tX6tr7vV) and the course database mm2db.net.
