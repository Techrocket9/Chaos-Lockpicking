# RRB-LMG-Q4G: testing any spring-timed code exactly, and fast

2026-12-03, smm2recomp (v3.0.3, title-screen play, private build `build/smm2_rrb`). The one line of attack left is
guessing the maker's hand-entered code (README, "Attack strategy"; `spring_codes.md`). Until now a code could only be
tested by compiling a walking route for Mario, which worked for rows 15 and 17 and cost a full run of 2.5 minutes.
This note makes every code testable: Mario is *placed* under each block instead of walked there, and many codes run
from one boot. Marks: *seen* (in the runs named), *inferred*.

**In short.**

- **A placed Mario gives bit for bit what a walked one gives** (`wp_S2b` against `sc_S2b`). So a code is fully
  described by its list of (block, spring pass), and how Mario gets from place to place does not matter as long as
  he touches no star.
- **All six rows are measured** (release times below), and **where he stands under a block does not matter**:
  anywhere within 0.3 tile of the block's middle gives the same star on the same update (`tr_stand`).
- **The roof is walled in two by the coin blaster on column 227**: stars from the right half of the top row
  never reach the pen unless Mario knocks the blaster off first. That is the maker's "you can also kill a blaster
  at the top", and it is one more yes/no in his code.
- **A trial loop for codes**: the game is forked at update 1,980 and each code runs from there to 13,400 (three
  drops) with nothing drawn: 15 to 25 seconds a code per job, three jobs at once, against 150 to 220 seconds for a
  plain run. About 5,000 to 15,000 codes a day on this Mac.
- **The first tier of natural codes** (320 row-by-row sweeps, blaster left standing) is in "Tier 1" below.
- **The first two drops are not chaotic across a family of similar codes**: within the top-down sweeps drop 1 is
  killed by about four codes in ten and drop 2 by two in ten, where chance is one in fifteen. Three drops are
  therefore a weaker screen than they look, and the early drops say something about which family a code is in.

## Placing Mario: `LOCK_WARPS`

`LOCK_WARPS="N:x:y,N:x:y,..."` (recomp/patches/lockhook.c) writes Mario's position (pixels, y up, his three
position copies) at each listed pad-script position, before the game's update of him. A code is run as: base pad
`30 -`, `1916 RIGHT`, then nothing; Mario put under each block **36 updates before the spring lifts him** and back on
the waiting spot ((235.506, 14.0), where the floor opens at 12,233) **26 updates after**. `warp_code.py plan <code>`
prints the list.

**It is exact** (*seen*): S2b, the 14-star code of `spring_codes.md`, by warps (`wp_S2b`) against the same code
walked by a compiled pad (`sc_S2b`): the same 14 stars on the same updates, the same pen phases (4 169 172 194 196
206 223 231 412 415 425 437 442 450), every record of all 8 Goombas equal to 13,376 (2,554 records), the stars' states
equal at 12,232, 12,600, 13,000 and 13,300. Only the actors' serial numbers are shifted, by 4. (S2b's offsets at
drops 1, 2, 3 are -31, +51, +33: an earlier line of the README had the last two swapped.)

## Release times, all six rows

Pass k of the spring line (period 256; seven springs, columns 219, 221, 223, 225, 229, 231, 233, bottom turns
1,734, 1,729, 1,723, 1,718, 1,707, 1,702, 1,697 + 256 j): the spring of column c lifts a Mario standing in gap row r at

    lift = bottom(c) + 256 (k + 1) + L(r),      the star is out of the block at   bottom(c) + 256 (k + 1) + B(r) + 14

| Gap row r | 15 | 17 | 19 | 21 | 23 | 25 |
|---|---|---|---|---|---|---|
| L(r), lift | 3 | 25 | 46 | 64 | 89 | 110 |
| B(r), bump | 5 | 30 | 51 | 69 | 94 | 115 |

Rows 15 to 19 were *seen* before (`spring_codes.md`); rows 21, 23 and 25 are *seen* in `wp_D_LR` (row 21 was
estimated 72 and is 69; the lifts of 21 to 25 are the bump minus 5, *inferred*). Pass 0 of row 17 is the entry's
own bonk into (218, 18) (lift 2,015, star 2,034), which happens if he just stands where he arrives. Passes up to
about 37 put a star in the pen before 12,233.

**The eighth spring** (x 235.5, y 18 to 26, period 170; *seen* 2026-12-04). Its turn j at the bottom is at 1,905 +
170 j, and it bumps the block over a Mario standing at x 235.5 in gap rows 19 to 25 (code syntax `8:19@12`: gap row
19 at turn 12):

| Gap row r | 19 | 21 | 23 | 25 |
|---|---|---|---|---|
| lift, after the turn | 3 | 25 | 46 | 67 |
| bump, after the turn | 5 | 30 | 51 | 69 |
| the star's journey to the pen | 756 | 725 | 425 | 414 with the blaster off; shut in on the roof with it standing |

The star is out 14 updates after the bump. Lifts and bumps are from one plain run with the actors logged
(`e8_probe`: lifts at 2,248, 2,440, 2,631 and 2,822 after the turns at 2,245, 2,415, 2,585 and 2,755; bumps at 2,250,
2,445, 2,636, 2,824; in that run Mario was put onto three of the four stars at the next warp, so it gives no
journeys). The journeys are from `tr_e8`, one star a trial: rows 19, 21 and 23 at turns 2, 3, 4, 5, 9, 14, 20, 27,
35, 44 and 53, the same number every time (no drift with the line's springs, unlike the right half of the rows
below); row 25 with the knock-off first (`kill@2210`) at turns 3, 5, 9, 14, 20, 27, 35 and 44, and once without it
(no pen entry). The star of (235, 26) comes into the pen at x 213.756, the others at the common 212.756 ("The pen
entry is not one place", below).

**Where he stands** (`tr_stand`, one block hit from nine places, at (221, 18) and (231, 20)): 0.30, 0.15, 0.05 tile
left or right of the block's middle and the middle itself give the same single star, in the pen on the same update
(2,965 and 3,355). At 0.45 tile off he is within 2 px of the seam and frees two stars (his block and the neighbour),
as `spring_codes.md` found. So a person does not need to stand precisely, and a seam is not something he can hit
on purpose.

## The roof and the coin blaster

Stars from the top block row (26) travel on the roof (y 27 to 29.5). The coin blaster standing on top of column 227
walls the roof in two (*seen*, `wp_D_LR`):

- stars from (219..225, 26) bounce off its left side (x 226.51), go left and drop into the pen;
- stars from (229..233, 26) bounce between its right side (x 228.49) and the wall at x 236.51 **for good**: three of
  them were still there at 13,376, and 33 of that code's 36 stars were in the pen.

**Knocking the blaster off** frees the right half: a jump at x 227.5 in gap row 25 hits the hidden block behind it
(`mp_A`, and `wp_kill_D`: A held 8 updates from pad position 2,209 with Mario put at (227.5, 25.0) at 2,195; 36 of
36 stars in the pen). The blaster is up there from about 2,150. In `warp_code.py` this is the token `kill@2210`.
It is the maker's own second input ("You can also kill a blaster at the top any time due to an invisible block
behind it; this affects how stars at the top move"). Only Mario can free roof stars, and only before 12,233.

**It also changes the output machine** (2026-12-04; the README, "The output machine" and "Attack strategy"): with
the roof blaster dead, one of the two Goomba blasters fires one more Goomba, at 12,325, and the seesaw's first swings
are different. Codes with no star from the roof put the same stars into the pen either way and still give different
drops: `tr_blaster_auto` and `tr_blaster_noauto` (ten codes each, `K.D4m.<sweep>.a2` and `.n2`: rows 23 to 17) are
the twins of the same codes in `tr_tier1C`. A code named `K.<name>` is the code `<name>` run from the blaster-off
base (`trialsB.sh`).

## What order a person can enter

*Inferred* from the star journeys (`more_stars.md`) and these runs; it ranks codes, it does not exclude any.

- A star slides right along the gap row above its block to column 227 (stars of the right half go to the right wall
  and back first: 443 updates from lift to pen for (221, 18), 839 for (231, 20)), goes up column 227 to row 25, left
  along row 25 to x 217 and down the shaft into the pen. So **every star crosses rows above its block, column 227
  and row 25**, and Mario loses any star he touches (and the code with it).
- **Top-down (row 25 first) never has a star in Mario's row.** Bottom-up needs waits: a row is clear about 180
  updates after the last release below it, row 25 only 600 or more after row 24's.
- Going down a row: stand on the donut of column 227 (it drops after 20 to 45 updates). Going up: the vines at
  x 217 or the ladder at x 226..228. Both the donuts and the ladder are new in the live version (the first upload
  had star blocks in column 227 and no ladder), so the maker changed the room to move between rows in the middle.
- Seven spring columns in five rows plus the entry's own star are 36 stars in passes 0 to 35, which fits the 200
  seconds almost exactly; a sixth row does not fit whole.
- Seen in the batch: a top-down code that starts row 25 in the middle with the entry's star taken (`D5.OUT.a1...`)
  loses that star to Mario (it comes along row 25 while he stands there), so it gives the same result as the code
  without it.

## Many codes from one boot

`LOCK_TRIALS` (the trial loop of 3V8-C74-BMF) with `LOCK_TRIAL_WARPS=1` takes one line per code, `name warp-list`,
forks the game at `LOCK_TRIAL_AT` and runs the scene update `LOCK_TRIAL_TICKS` times with the warps applied.
`LOCK_TRIAL_CROSS="prof:field:value,..."` adds crossing events to each result line (an actor of a profile passing a
coordinate or a speed, edge-triggered; up to 8 rules). `LOCK_TRIAL_SNAP="prof[+prof...]:first:step:count"` adds
where every live actor of those profiles is after the updates first, first + step, ... as
`"snap": [[update, serial, profile, x, y], ...]` (pixels): for a slow variable that no crossing shows. Used here
through `levels/RRB-LMG-Q4G/trials.sh <name> <trials file> [jobs] [ticks]`:

- fork at update 1,980 (Mario at rest in row 17 after the run in, no button down), 11,420 ticks to 13,400;
- rules `95:x:3720` (a Goomba reaches x 232.5), `47:y:<192` (the icicle leaves y 12), `95:vy:3.2` (a Goomba's
  defeated hop: the icicle's kill does not go through the enemy death function), `244:y:<256` (a star falls below
  y 16, into the pen);
- since 2026-12-04 a snapshot of the Dry Bones (profile 162) every 50 updates from 12,300, 52 of them
  (`SNAP=162:12300:50:52` by default; `SNAP=` for none). `db_ratchet.py <trials.jsonl>...` turns it into the Dry
  Bones' distance from the seesaw's pivot and tabulates each drop's offsets by it. The other results are the same
  with and without the snapshot (20 of 20 codes);
- `warp_code.py trials <file> <name=code>...` writes the lines, `warp_code.py score <trials.jsonl>` prints, per
  code, the stars in the pen and the nearest Goomba's offset at each drop (K = killed; a drop "passes" if killed or
  at 14..17, the window with LEFT).

**It is exact** (*seen*, `tr_val`): S2b gives -31, +51, +34 in a trial against -31, +51, +33 plain, and the top-down
code of `wp_D_LR` +14 kill, +31, +23 against +14 kill, +31, +22, with all 33 pen phases equal. A trial's update
labels are one more than a plain run's log (drops at 12,797, 13,050, 13,362), and the plain pen phase is (trial
entry + 1) mod 462. **From the blaster-off base too** (2026-12-04): plain runs of `D4m.LR.a2` give +15 kill, +34,
-10 with the blaster standing (`wp_tw_stand`) and -24, +33, -6 with `kill@2210` in the pad (`wp_tw_kill`), the
numbers of `tr_tier1C` and `tr_blaster_auto`; and in `wp_dbK` (`D4m.IN.a2` with the kill) every Goomba reaches the
icicle's column on the update the trial says (12,657, 12,771, 12,853, 12,939, 13,076, 13,219).

**Rates** (*seen*): a plain run to 13,400 takes 131 to 144 s on an idle Mac and 150 to 218 s beside other
instances. A trial takes 15 to 25 s per job with three jobs when the Mac is otherwise calm, 26 to 63 s when candidates
of 3V8-C74-BMF are being checked at the same time.

**The fork hang** (*seen*, fixed): two of the first nine forked trials stopped at 0% CPU in `svc_arbitrate_lock`
(runtime/kernel.c): a guest mutex owned by a game thread that does not exist in the forked child (reached from an
enemy's death into sound code). `LOCK_TRIAL_TAKE_LOCKS=1` lets a trial child take such a mutex instead of waiting
(`recomp/patches/apply.sh` patches kernel.c; without the variable, or outside a trial child, nothing changes).

**Not in a trial**: pad input (the game's pad polling is outside the scene update the loop calls; the pad script
stands still while a trial runs). So LEFT in the cell needs a plain run (the scoring allows for it instead). A
blaster kill *before* the first star can go into the base run (`trialsB.sh`: the base run jumps at 2,210, the fork is
at 2,262, codes start at lift 2,298 or later).

**A jump in a trial** (2026-12-04, `build/smm2_rrb3`): a warp entry `N:x:y:j` puts Mario there and then changes his
state to the jump state (3) by the game's own change-state function (main+0x15e3fb0 in v3.0.3, called as (player,
3, 0) before the scene update; the address and the state number are from the notes in `reference/smm2-hooks`,
`syms/main.sym` and `include/smm2/player.h`). With no button held it is the shortest jump, and in gap row 25 that
still bumps the hidden block under the roof's coin blaster. `warp_code.py` writes it for a `kill@N` token: Mario is
put at (227.5, 25) at N - 15, jumps at N, and goes back to the waiting spot at N + 30. **It gives what a real jump
from the pad gives** (*seen*, `tr_jumptest`): the code `D6L.LR.a2g0` from the blaster-standing fork with a jump entry
at 2,209, 2,210 or 2,211 puts 38 stars into the pen and gives offsets +16, +21, +21, +7, +13, +29, +21, +36 with
all 74 crossing events equal to the line of the same code from the blaster-off base (`K.D6L.LR.a2g0` in
`tr_tier1D_kill_auto`, where the pad pressed A); without the jump entry it is 35 stars and other offsets. So **a
knock-off in the middle of a code is now a trial like any other**. Not checked: a jump anywhere else (it was only
needed here), and a jump while a star is at the blaster.

**Codes that begin the same share that part of the run** (2026-12-04, `build/smm2_rrb4`; `LOCK_TRIAL_TREE=<slice>`
in the environment of `trials.sh`). The hook reads every line first, sorts the codes by warp list and cuts the sorted
list into slices of `<slice>` codes. A slice is one fork at 1,980, in which the game runs once to the first update
where the slice's lists differ, then forks a child for each group of lists that go on the same way (one after the
other; the last group goes on in the same process), and so on down to single codes, which run to the end and write
the usual line. Every code still sees every update of the game from 1,980, so nothing is modelled.

- *Seen* (`tr_treetest`): 24 codes of `tr_sh39a` (`T6.LR.<z0, a1, n1, r1><g0, gs, g1>.<s, m>.L38`, two slices of 12)
  give lines equal to the ordinary mode's in every field but the times: "die", "warps", all 67 to 76 "cross" events,
  "snap" and "end".
- The saving is the shared part and nothing else. In that test the six codes of a start share little (the gaps part
  at pass 8, the knock-off at about pass 16): 4.7 code-lengths for six codes, and the wall time agreed (344 s for
  24 codes on two jobs, beside three ordinary jobs whose own codes took 37 s each just then). A family that differs
  only late saves far more ("The shaft routes with every sweep", below).
- `"ms"` in a line is the time since its slice began. `LOCK_TRIAL_SECONDS` bounds each stretch between two forks.
- A child that dies leaves one line `{"name": <the first of its codes>, "fail": <status>, "lost": <how many it
  had>}`, so after a tree batch `warp_code.py missing <trials file> <trials.jsonl> <out>` lists the lines that have no
  result, to be run again (the queue scripts do it).
- **The Mac gives the trials about three jobs' worth** (*seen once*, during that test): with five trial processes
  (three ordinary, two of the tree) a code took 37 s instead of 22, the same number of updates a second in all. So
  three jobs it stays.

**Stopping at the first missed drop** (`LOCK_TRIAL_STOP_MISS=<n>`, the same build, with or without the tree). A trial
ends once n drops have gone by with no Goomba reaching x 232.5 14 to 17 updates after the icicle left: judged 61
updates after the drop, so the line still holds the offset of a Goomba up to 60 late, and looked at every 16
updates. The line's `"end"` says where it stopped. *Seen* (`tr_stoptest`, six codes, n = 1): each line is the
full-length line cut at its end, event for event; five stop at 12,864, after drop 1, and `T6.LR.a1gs.m.L38`, which
passes three drops, at 13,728 after the fourth. For a search this costs nothing (a code that misses a drop is not
his); for the pooled statistics such a line has only the drops up to the miss.

**Private builds.** All of this runs from copies of `build/smm2` in `reference/smm2recomp/recomp/` rebuilt with the
new hooks (`cp -Rp build/smm2 build/<name>`, `make GAME=smm2 B=build/<name> all` in the clone;
`RECOMP_BUILD=build/<name>` for `recomp/run_course.sh` and `run_trials.sh`, `BUILD=` for `trials.sh` and
`trialsB.sh`), so the binary that other work starts was never replaced: `build/smm2_rrb` (eight-drop batches up to
2026-12-04), `build/smm2_rrb2` (room for the events and the line length of a full-length trial), `build/smm2_rrb3`
(the same plus jump entries), `build/smm2_rrb4` (the same plus `LOCK_TRIAL_TREE` and `LOCK_TRIAL_STOP_MISS`).

## Tier 1: row-by-row sweeps

`warp_code.py trials <file> tier1` writes them: 400 codes, 320 distinct as warp lists.

- **Rows**: D5 (25, 23, 21, 19, 17), U5 (17..25), U15 (15..23), D6 (25..15), U6 (15..25).
- **Sweep of each row**: LR, RL, OUT (225, 223, 221, 219, then 229, 231, 233), OUT2 (229, 231, 233, then 225..219),
  IN (219..225, then 233, 231, 229), IN2 (233, 231, 229, then 219..225), and the alternations LR/RL, RL/LR,
  OUT/OUT2, OUT2/OUT from row to row.
- **Entry's own star** taken (a) or not (n); **first pass** 1 or 2; **a pass left out at each row change** (g1) or
  not (g0). Codes are cut at pass 37.

Names read `D5.RL.a2g1`. The blaster is left standing in all of them (tier 1A).

**Result** (`tr_tier1A`, 320 codes, 2026-12-03; `warp_code.py score`, `tier_stats.py`, `tier_fit.py`): **none
passes three drops.** 17 pass two of the three. In the window (offset 14 to 17) per drop: 84, 53 and 10 codes;
killed without LEFT: 68, 43 and 2.

| Rows | Codes | Drop 1 | Drop 2 | Drop 3 | Stars in the pen |
|---|---|---|---|---|---|
| D5 | 80 | 38 | 19 | 3 | 29 to 33 |
| U5 | 80 | 31 | 17 | 3 | 29 to 33 |
| U15 | 80 | 8 | 12 | 3 | 31 to 36 |
| D6 | 40 | 5 | 5 | 0 | 32 to 35 |
| U6 | 40 | 2 | 0 | 1 | 33 to 38 |

The best: `D5.RL.a2g1` +15 kill, +15 kill, -14; `D5.RL-LR.a2g0` +15 kill, +15 kill, -7; `D5.IN.a1g1` +14 kill,
+15 kill, -18; `U5.OUT-OUT2.a1g1` +14 kill, +15 kill, +26.

**What the early drops respond to is the number of stars** (the README's table, "The first two drops count his
stars"): the first target Goomba comes about 3 updates later per star, so drop 1 is passed by six codes in ten with
29 or 30 stars in the pen and by one in 74 with 35 or more; drop 2 is best at 30 to 33 stars. Below 22 stars no code
passes drop 1 (`tr_nscan`, 0 of 79), at 28 nine of ten do: the README has the whole table. The order of the code
(top-down or bottom-up, the sweep) makes no difference that shows. At drop 3 the offsets are in two heaps, around
-12 and around +25, and the window between them is hit once in 30.

## Bottom-up from where he lands, with the knock-off at the top (`tierU5K`)

`warp_code.py trials <file> tierU5K` writes them (160 codes, 2026-12-04). The thought: Mario lands in row 17, so the
order that needs no trip first is rows 17, 19, 21, 23, 25; at the top row he is one step from the hidden block, and
the maker names the knock-off as part of the input; and the first block can be had at the entry's own pass (pass 0,
lift 2,015 to 1,999 for columns 219 to 225 of row 17) if he steps under it at once instead of taking the entry's
star or letting that pass go. No earlier tier had a knock-off inside a code or a block at pass 0.

- Rows 17 to 25, the ten sweeps of tier 1; **start** `z0` (no entry star, first block at pass 0; only the sweeps
  that begin at 219 or 225: LR, IN, OUT, LR-RL, OUT-OUT2), `a1` (the entry's star, first block at pass 1) or `n1`
  (no entry star, first block at pass 1); a pass left out at each row change (`g1`) or not (`g0`); cut at pass 37.
- **Knock-off** `s` never (only written for `z0`: `a1`/`n1` with `s` are tier 1's U5 codes), `b` before the top
  row's first block, `m` in the top row between the two blocks either side of column 227, `e` after the top row's
  last block. The jump is 100 updates after the lift before it (Mario is at (227.5, 25) from 85 to 130 after that
  lift). One timing only: with the blaster standing the top row's right-half stars stay on the roof, and a later
  knock-off frees them at whatever place of their lap they are, so the jump's update should matter only through
  that (*not measured yet*).

Names read `U5.LR.z0g0.m`. In `warp_code.py` a place at pass 0 is allowed for row 17, columns 219 to 225 (Mario is
put there at 1,981, one update after the fork, without going to the waiting spot first).

## The shaft routes (`tierSH`)

The vines at x 234..238 take Mario from the bottom row's right end into the top row from the right (README, "The
input: the star room", "Routes": tested in `ow_right` and `ow_up`), in both of the maker's versions. A route that
uses them sweeps row 15 left to right, and the top row right to left. `warp_code.py trials <file> tierSH` writes
440 codes (as warp lists; `tierSHa` the 176 whose other rows are swept left to right or right to left only,
`tierSHb` the other 264):

- **Route** `S5` rows 15, 25, 23, 21, 19 (he walks left off row 17 at once and drops to row 15); `S6` the same and
  row 17 last, as far as the passes go; `T6` row 17 first, then 15, 25, 23, 21, 19.
- **Pattern**: the sweeps of the rows after the top row, tier 1's ten (one for all, or two in turn from row 23).
- **Start** `a1` the entry's star and the first block at pass 1, `n1` no entry star; for `T6` also `z0` (row 17 left
  to right from the entry's own pass) and `r1` (row 17 right to left from pass 1).
- **Gap** `g0` a block at every pass, `gs` one pass let go at the shaft, `g1` one at every change of row.
- **Knock-off** `s` never, `m` as he crosses column 227 in the top row (100 updates after the lift at (229, 26)).

Names read `S5.LR-RL.n1gs.m`. Cut at pass 37 like tier 1. Not checked for any of these: that a person can make
every change of row in the time the code gives him (a trial places him).

**Run to the last passes** (`tierSH39a`, `tierSH39b`; names end `.L38` or `.L39`): the routes `S6` and `T6` cut at
pass 38 and at pass 39 instead of 37, so one or two places more at the end (280 codes with the plain sweeps, 420
with the others). Why: he added 20 seconds (five passes) to the entry time between his two uploads, so his code
very likely runs into passes 36 to 39; and a route that ends in row 17 can take pass 39 (lift 11,940 to 11,999)
and still reach the waiting spot, down the donut at (227, 16) and along row 15 (about 150 to 170 updates of the
250 left). The whole serpentine is then passes 1 to 39 with no pass let go: row 15 left to right, the shaft, row
25 right to left, 23 left to right, 21 right to left, 19 left to right, and 233, 231, 229, 225 of row 17
(`S6.LR-RL.a1g0.s.L39`).

**When the knock-off is made** should not matter within a pass: the three stars shut in on the roof's right half
(from 233, 231 and 229 of the top row) bounce between the blaster and the right wall with a period of about 257
updates, and a knock-off frees each at its next turn at the blaster, so the pen entry depends on the knock-off's
time only through which turn that is. By the travel times the turns fall just before the lift at (229, 26) and
about 243 after it, so every knock-off made while he walks from 229 to 225 should give the same stars.
`tr_killscan` checks it (`S5.LR-RL.a1g0` with the knock-off 45, 70, 130, 160 and 185 updates after that lift,
against the 100 of `tr_sha`).

**With the eighth spring's blocks** (`tierSH39aE`, `tierSH39bE`; `warp_code.with_eighth`). The four blocks of column
235 sit where these routes turn round: he comes into the top row past (235, 26), and rows 23, 21 and 19 have their
right end there. The eighth spring has its own period, so a block of column 235 costs no pass of the line: it fits
between (233, r) and the place before or after it. `with_eighth` adds (235, r + 1) to a code in each of gap rows
25, 23, 21, 19 that has (233, r + 1): at the eighth spring's first turn that leaves 62 updates clear of the
neighbouring lifts, tried **after** the hit at 233 first and before it second; row 25 only in codes with a knock-off
(the star is shut in otherwise) and not within 81 updates of it. Names get `.E<number of blocks added>`. `tierSH39aE`
is the 280 codes of `tierSH39a` with these (14 with one block, 80 with two, 126 with three, 60 with four: up to 42
stars). Not generated: "before 233" tried first, which is the order a player coming in from the shaft would meet
them in the top row.

## The shaft routes with every sweep (`tierMX`, `mx_queue.sh`)

The next ring round the plain codes (2026-12-04): the same routes, but each row after the top row swept in its own
way instead of one way for all rows or two in turn.

- **Eight sweeps**: a row taken a half at a time, either half first, each half inwards or outwards. Six are tier
  1's (`LR`, `RL`, `OUT`, `OUT2`, `IN`, `IN2`); the two new ones begin and end beside the middle ladder: `OI` (225,
  223, 221, 219, then 233, 231, 229) and `OI2` (229, 231, 233, then 219, 221, 223, 225). No batch before had them.
- **A variant** is a route, a start, a gap rule, a knock-off and the top row's sweep, all as in `tierSH` (`RL` or
  `IN2` for the top row: the two that begin at the shaft), written `S6:a1gs:m:RL`. `warp_code.py trials <file>
  tierMX:<variant>[:<lasts>]` writes every combination of sweeps for the rows after the top row, each cut after
  passes 36, 37, 38 and 39, a code equal to an earlier one left out. For `S6:a1gs:m:RL` that is 6,656 codes: 512
  that end with row 19 (pass 36: five whole rows) and 2,048 each with one, two and three blocks of row 17.
- **Names** read `S6x.RL.OUT-LR-IN2-RLc2.a1gs.m.L38`: route, the top row's sweep, the sweeps of rows 23, 21, 19 (and
  17), start and gap, knock-off, last pass. `RLc2` is the first two blocks of `RL`; a row the cut leaves nothing of
  is not named.
- **Run** by `sh levels/RRB-LMG-Q4G/mx_queue.sh <variant>...` (detached; its header has the command): for each
  variant one batch `mx_<variant>` in the shared-prefix mode with a stop at the first missed drop, then the lines
  still without a result the ordinary way, a summary appended to `scratch_spring/mx_summary.txt` (`warp_code.py
  passes`: codes by drops passed in a row, and every code that passes three), and every code that passes four drops
  run through all 60 (`mx_<variant>_deep`); a code that passes eight there raises a notification on the Mac. A
  queue that was cut off is started again with the same command (it runs what has no result). `touch
  scratch_spring/mx_stop` stops it before the next variant. The batches are named `mx_*`, not `tr_*`, so
  `pool_fit.py` does not pool them: a stopped line has its later drops only if it passed the earlier ones.
- **A check that comes with it**: 16 codes of the first variant are also in `tr_sh39a` and `tr_sha` (run the
  ordinary way) and 24 in `tr_shb` and `tr_sh39b`; `warp_code.py audit <trials file> <trials.jsonl> <other trials
  file> <other trials.jsonl>` compares the lines of the codes two batches share.

- **Result of the first variant** (`mx_S6_a1gs_m_RL`, 2026-12-04): 6,656 codes in 5,823 s on
  three jobs, no child lost (two more jobs ran the first upload's probe during its first ten minutes): **0.87 s a
  code, about 99,000 codes a day.** 5,281 pass no drop, 1,228 one, 134 two, 11 three, 2 four, **none five.** The
  two that pass four were run through all 60 drops (`mx_S6_a1gs_m_RL_deep`): `S6x.RL.OI2-OUT-OUT2-RLc3.a1gs.m.L39`
  (36 stars) and `S6x.RL.RL-IN-RL-OUTc2.a1gs.m.L38` (38 stars) both miss the fifth and go no further. The audit:
  the 40 codes this batch shares with `tr_sh39a`, `tr_sha`, `tr_shb` and `tr_sh39b` have the same lines up to where
  the shorter one stops. No other variant has been run (a queue of them is days: the owner's call).

## Each block's travel time

`tr_travel` (one block per trial, passes 2 and 5): updates from the star's appearing to its fall into the pen.

| Gap row | 219 | 221 | 223 | 225 | 229 | 231 | 233 |
|---|---|---|---|---|---|---|---|
| 15 | 486 | 454 | 422 | 390 | 840 | 808 / 817 | 776 / 785 |
| 17 | 455 | 423 | 391 | 359 | 873 | 850 / 841 | 809 |
| 19 | 424 | 392 | 360 | 328 | 860 / 851 | 819 / 810 | 778 |
| 21 | 393 | 361 | 329 | 297 | 811 | 779 | 747 / 756 |
| 23 | 680 / 689 | 648 / 657 | 625 / 616 | 593 / 584 | 520 | 488 | 456 |
| 25 | 371 | 329 | 287 | 287 | never | never | never |

(Pass 2 / pass 5 where they differ.) **Some journeys take 9 updates more or less at another pass** (the right half
of rows 15 to 21 and the left half of row 23): the travel time is not one number per block, so a code's pen
phases cannot be had from a 42-entry table alone; something on the way has its own period (*not found*; the README's
open question "the extra 9 updates"). A table by block *and* pass (42 x 38, one trial of 38 places for each of 42
shifted arrangements, as stars do not touch each other) would settle it.

**From every trial** (2026-12-04, afternoon; `pool_fit.py travel`). No new run was needed: the batches already hold
about 66,000 journeys. 2,013 codes have stars that match their code one for one (a trial's stars in the order of
release against the code's places). Travel here is the update the star falls into the pen (the crossing event at
the pen's mouth, x 212.8) less `warp_code.appear_time`, which is one more than the numbers above.

- **One number per block for most journeys**, blaster standing:

  | Gap row | 219 | 221 | 223 | 225 | 229 | 231 | 233 |
  |---|---|---|---|---|---|---|---|
  | 15 | 487 | 455 | 423 | 391 | 841 | 809 | 777 or 786 |
  | 17 | 456 | 424 | 392 | 360 | 874 | 842 or 851 | 810 |
  | 19 | 425 | 393 | 361 | 329 | 852 | 811 | 779 |
  | 21 | 394 | 362 | 330 | 298 | 812 | 780 or 789 | 748 |
  | 23 | 681 | 649 | 617 | 585 | 521 | 489 | 457 |
  | 25 | 372 | 330 | 288 | 288 | shut in | shut in | shut in |

  and 472 for (218, 18), the entry's own. Every star goes right first: one from the left half turns up column 227 at
  once, one from the right half turns at the right wall (hence 750 to 880).
- **The top row depends on the blaster.** With it off the seven blocks take 666, 666, 624, 582, 540, 498 and 456:
  the star runs right along the whole roof to the far wall before it comes back (with it standing the left half's
  stars turn at the blaster: 372, 330, 288, 288). A star shut in on the right half and freed by a knock-off later in
  the code takes its 540, 498 or 456 and whole turns of the roof's right half on top (seen: +252, +504, +1,008 or
  1,050, +1,512 or 1,554).
- **The "9 updates" are the eighth spring.** On the right half of rows 15 to 21, and for row 23's left half (whose
  stars pass the right side too), the journey is 5, 9, 14 or 18 updates longer at some passes, mostly every second
  pass and in a pattern that drifts along the run: two passes are 512 updates and three periods of the eighth
  spring are 510, so the star meets that spring two updates further on in its stroke each time. For instance (233,
  18): 810 at every odd pass; at the even ones 810 to pass 6, 819 to pass 14, 828 to pass 24, 819 after. (229, 18):
  874 at every even pass and at the odd ones from 3 to 17 (879 at pass 1); from pass 19 on the odd ones give 879,
  883, 879, 883, 879, 879, 892, 888, 892, 883, 883. *Seen, not read in the code*; `pool_fit.py travel` prints the table by pass.
- **A bump under a passing star sends it back.** The large jumps belong to single blocks and are set by the code's
  later hits: (223, 24) takes 617, or 1,145 to 1,160 when (219, 24) is hit two passes after it (every right-to-left
  sweep of row 23: more than half of the codes that hit that block); (225, 24) 1,074; (219, 22) 908 or 917; (233,
  22) 1,090; (223, 16) 901; (233, 24) 809 or 818; (221, 26) 448; (221, 22) 404.
- **How far a table goes.** With the commonest value for every block, pass and blaster state, 1,070 of the 1,815
  codes without a knock-off inside them have all their stars right; 641 have one star off the table, 102 two and 2
  three (77 of 1,806 cells hold more than one value). So a code's pen can be worked out without playing it, but
  not from a table alone: it also needs each star's path (which block it is over at each update) and what a bump
  does to it. With that, a trial could start at the pen (README, "Recommendation").
- **The pen entry is not one place** (2026-12-04; every crossing event of every batch, 87,662 entries). Seven
  entries in eight are the common one: down the shaft at x 212.756, moving left, falling at 4 px an update. Each
  star of the top row has a place of its own, the same in every code:

  | Block | 219 | 221 | 223 | 225 | 229 | 231 | 233 | 235 |
  |---|---|---|---|---|---|---|---|---|
  | blaster standing | 212.556, right | 213.006 | 213.631 | 213.306, right | shut in | shut in | shut in | shut in |
  | blaster off before the hit | 214.006 | 212.931, right | 212.631 | 213.256 | 213.056, right | 212.506 | 213.131 | 213.756 |
  | hit first, knocked off later | | | | | 213.056, right | 212.881 | 213.881 | |

  ("right": moving right at the crossing.) A few bumped stars come in elsewhere too ((221, 22) at 214.256 in 8 of
  1,057; (221, 26) at 214.496 falling at 3.125 in 6 of 600). In the pen x turns every 33 updates and y every 42, so
  a star's state there is a pair of phases, and the update of the entry names it only together with the place
  (*inferred* from the two periods: 66 x 42 = 2,772 states in six families of 462 that time does not mix, more if
  the pen's walls leave a star its sub-pixel place: the places above are not whole pixels apart). Nothing in the trials depends on this (the game does
  it); a table or a tool that writes a pen has to carry the place as well as the update, and `warp_code.py score`'s
  "pen phases" are right for every star but the top row's.

## State of the batches (last brought up to date 2026-12-04: nothing of this level is running)

All batches are detached (`nohup`), append one JSON line per code to `runs/<name>/trials.jsonl` and print `wall N s`
to `scratch_spring/<name>.out` when done; nothing has to be kept alive.

| Batch | What | State |
|---|---|---|
| `tr_tier1A` | tier 1, blaster standing, three drops | done, 320 of 320 |
| `tr_stand` | one block from nine standing places | done |
| `tr_travel` | each block alone, passes 2 and 5 | done, 84 of 84 |
| `tr_nscan` | tier-1 codes cut after 14, 18, 21, 23, 25, 27 places (D5, U5, U15; LR, RL, OUT, IN2, LR-RL; with and without the entry's star): 180 codes, **eight drops** | done, 180 of 180 |
| `tr_tier1A8` | tier 1's D5 and U5 codes again (160), **eight drops** | done, 160 of 160 |
| `tr_tier1D`, then `tr_tier1D_kill_auto`, `tr_tier1D_kill_noauto` | top-down six rows **run to the last pass (39)**, first pass 1 to 5, a pass let go at row changes or not, the ten sweeps, with and without the entry's star: 200 codes with the blaster standing, then the same with it knocked off in the base run (100 + 100); eight drops | all three done, 200 + 100 + 100 (2026-12-04); none passes more than two drops in a row, with the blaster standing or off (off: 173 pass none, 24 one, 3 two); read with `tier_fit.py`, `late_stars.py` and `warp_code.py score` |
| `tr_blaster_auto`, `tr_blaster_noauto` | the twins: ten codes each of `tr_tier1C` with no roof star (rows 23 to 17, first pass 2, the ten sweeps; with and without the entry's star), from the blaster-off base; eight drops | done, 10 + 10 |
| `tr_snap_stand`, `tr_snap_kill` | the twins' `.a2` codes again, blaster standing and off, **with the Dry Bones' place** ("snap") | done, 10 + 10; every offset as before |
| `tr_snapA`, then `tr_snapB_auto`, `tr_snapB_noauto` | `tr_tier1A8`'s 160 codes (blaster standing) and the 200 blaster-off codes of `tr_tier1D_kill_*` again, **with the Dry Bones' place**; eight drops | done, 160 + 100 + 100 (2026-12-04). Read with `db_ratchet.py <the three trials.jsonl>` (and `--list`) |
| `tr_tier1B_auto`, `tr_tier1B_noauto` | **tier 1B, never run before**: tier 1's five-row codes (`B.D5.*`, `B.U5.*`: rows 25 to 17 top-down and bottom-up, the ten sweeps, first pass and gap variants; 100 with the entry's star, 100 without) from the blaster-off base, eight drops, with the Dry Bones' place | both done (100 + 100, 2026-12-04): none passes more than two drops in a row. Read with `warp_code.py score` and `db_ratchet.py` (which takes `B.` names as blaster off) |
| `tr_jumptest` | the check of the jump entry ("A jump in a trial"): `D6L.LR.a2g0` from the blaster-standing fork with a jump at 2,209, 2,210, 2,211 and without; `BUILD=build/smm2_rrb3` | done, 4 of 4 |
| `tr_u5k` | **the bottom-up family with a knock-off** (`tierU5K`, 160 codes; trial file `scratch_spring/t_u5k.txt`, codes in `t_u5k.txt.codes`); eight drops, the Dry Bones' place, `BUILD=build/smm2_rrb3` | done, 160 of 160 (2026-12-04): **none passes more than two drops in a row** (153 none, 6 one, 1 two; 30 to 36 stars; in the window per drop 7, 9, 12, 14, 33, 19, 15, 23; most in the window `U5.OUT-OUT2.n1g0.b`: +58, +14 kill, +12, -3, +15 kill, +14 kill, -4, +17). Read with `warp_code.py score` and `db_ratchet.py` (which does not know these names' blaster state: `.s` standing, `.b` `.m` `.e` off from the jump on) |
| `tr_full_stand`, then `tr_full_kill_auto`, `tr_full_kill_noauto` | **full-length trials, all 60 drops**: codes whose first eight drops are known, spread over the stars in the pen: 67 with the blaster standing (20 to 36 stars, four a count), 33 + 33 with it off (28 to 39, three a count). Each line has every Goomba's passing of x 219 (rule 4) and x 232.5, the 60 drops, kills, pen entries and the Dry Bones every 50 updates to 30,050. `trials.sh` with 28,100 ticks (`trialsB.sh` 27,818), `BUILD=build/smm2_rrb2` (the hook with room for that many events), `SNAP=162:12300:50:356`, `CROSS` with `95:x:3504` added | all three done (67 + 33 + 33, 2026-12-04; 15 to 17 minutes each). Read with `full_fit.py classes|far|curve|codes|state|like <the three trials.jsonl>` (`LIKE_LOO=1` for the yardstick): README, "All trials read together". No code passes more than two drops in a row from the first; the most in the window is 12 of 60 |
| `tr_sha`, `tr_shb` | **the shaft routes** (`tierSH`: 176 + 264 codes; trial files `scratch_spring/t_sha.txt`, `t_shb.txt`, codes in the `.codes` files beside them); eight drops, the Dry Bones' place, `BUILD=build/smm2_rrb3` | `tr_sha` done, 176 of 176 (2026-12-04, 23 minutes): **none passes more than two drops in a row** (141 none, 32 one, 3 two: `T6.LR.a1gs.s`, `T6.LR.r1g0.m`, `T6.LR-RL.n1g1.s`; 29 to 37 stars; in the window per drop 35, 18, 19, 18, 34, 6, 6, 33). `tr_shb`: see the next row. Read with `warp_code.py score` and `db_ratchet.py` (names ending `.m` are blaster off from the jump on) |
| `tr_killscan` | the knock-off time scan (5 codes, `scratch_spring/t_killscan.txt`): `S5.LR-RL.a1g0` with the knock-off at 4,678, 4,703, 4,763, 4,793, 4,818 | done, 5 of 5 (70 s): **the same 35 pen entries and the same eight offsets** as `tr_sha`'s `S5.LR-RL.a1g0.m` (4,733): +33, +24, -5, -18, +27, -5, -3, +16 kill |
| `tr_sh39a`, `tr_shb`, `tr_sh39b` | **the shaft routes run to pass 38 and 39** with the plain sweeps (`tierSH39a`, 280 codes, `t_sh39a.txt`); the shaft routes cut at 37 with the other sweeps (`tierSHb`, 264); the last-pass family's other sweeps (`tierSH39b`, 420); all eight drops, the Dry Bones' place, `BUILD=build/smm2_rrb3` | **`tr_sh39a` done, 280 of 280** (2026-12-04, 40 minutes): 231 pass no drop, 41 one, 7 two, **one three** (`T6.LR.a1gs.m.L38`, 38 stars, blaster off: +15 kill, +14 kill, +16, +12, +15 kill, +36, -4, +18; its `.L39` twin +44, +15, -6); of the first eight in the window: 93 none, 120 one, 50 two, 16 three, 1 four. The other two are queued behind `tr_sh39aE` (next row). Read with `warp_code.py score` and `POOL_ONLY=tr_sh39a pool_fit.py counts|best` (it knows that `.m` names are blaster off; `db_ratchet.py` does not) |
| `e8_probe` | a plain run to 3,000 with the actors logged: Mario put under (235, 20), (235, 22), (235, 24), (235, 26) for one turn of the eighth spring each | done: the lifts and bumps of "The eighth spring" above |
| `tr_e8` | **the eighth spring's four blocks, one star a trial** (42 codes, `scratch_spring/t_e8.txt`; 10,400 ticks, two jobs) | done, 42 of 42 (9 minutes): journeys 756, 725, 425, and 414 with the blaster off |
| `tr_sh39aE` | **the last-pass shaft routes with the eighth spring's blocks** (`tierSH39aE`, 280 codes, `scratch_spring/t_sh39aE.txt`, up to 42 stars); eight drops, the Dry Bones' place, `BUILD=build/smm2_rrb3` | done, 280 of 280 (2026-12-04, 39 minutes): 242 pass no drop, 31 one, 6 two, **one three** (`T6.RL.n1g0.m.L38.E4`, 39 stars: +17, +15 kill, +17, -6, +15 kill, +25, +5, +18); of the first eight in the window 83 none, 113 one, 65 two, 14 three, 5 four; 30 to 42 stars in the pen. Scores in `scratch_spring/score_sh39aE.txt` |
| `tr_treetest`, `tr_stoptest` | the checks of the shared-prefix mode and of the early stop ("Codes that begin the same share that part of the run"): 24 and 6 codes of `tr_sh39a` again, `BUILD=build/smm2_rrb4` | done, 24 of 24 and 6 of 6: the same lines as the ordinary mode |
| `tr_shb`, then `tr_sh39b` | the shaft routes cut at 37 with the other sweeps (`tierSHb`, 264, `t_shb.txt`); the last-pass family's other sweeps (`tierSH39b`, 420, `t_sh39b.txt`); eight drops (full length, no early stop), the Dry Bones' place, **in the shared-prefix mode** (`LOCK_TRIAL_TREE=44` and `47`, `BUILD=build/smm2_rrb4`, three jobs) | both done, no line missing: `tr_shb` 264 of 264 (1,255 s): 209 pass no drop, 49 one, 5 two, one three (`T6.IN.a1gs.m`, 37 stars: +15 kill, +16, +15 kill, -18); `tr_sh39b` 420 of 420 (1,511 s): 323 none, 91 one, 6 two. Read with `warp_code.py score` or `passes` and `POOL_ONLY=<batch> pool_fit.py counts|best` |
| `mx_S6_a1gs_m_RL` | **the shaft route with every sweep, first variant** ("The shaft routes with every sweep"): 6,656 codes, shared-prefix mode with a stop at the first missed drop, `BUILD=build/smm2_rrb4`, three jobs | done, 6,656 of 6,656 (summary in `scratch_spring/mx_summary.txt`): none passes five drops ("The shaft routes with every sweep", Result). The queue is idle; another variant is `sh levels/RRB-LMG-Q4G/mx_queue.sh <variant>...` |
| `v1a`, `v1_stoptest` | **the first upload** ("The first upload run in the game"): 24 codes through all 60 drops; 8 of them again with the tree and the early stop (`LOCK_TRIAL_STOP_WIN=12:15`); `MOD=title_mod_v1`, `BUILD=build/smm2_rrb5` | done, 24 of 24 and 8 of 8 |
| `v1_S`, `v1_T`, `v1_D`, `v1_TD` | **the first upload's families of plain codes** (`v1_code.py fam:<route>`: 174, 239, 2,995 and 2,844 codes; trial files `scratch_spring/t_v1_<route>.txt`, codes in the `.codes` files), shared-prefix mode with a stop at the first missed drop, three jobs | **stopped** (the first upload is no guide to the live code; "The first upload run in the game", at the end). `v1_S` done, 174 of 174 (463 s): 163 kill at no drop, 11 at the first only. `v1_T` cut off at 51 of 239: 38 none, 13 the first only. `v1_D` and `v1_TD` never started. `scratch_spring/v1_stop` is in place, so `v1_queue.sh` starts nothing. Not to be taken up again |
| `tr_cam` | **does it matter where he waits between hits?** `D5.LR` and `D5.RL` (rows 25 to 17, passes 1 to 35), each twice: parked on the waiting spot between hits (as every trial does), and standing against the right wall of the row he is working (x 236.51, row 17: 234.51), so that the camera stays up with him as it would for a player; trial file `scratch_spring/t_cam.txt` | done, 4 of 4: **the same in every number** (32 stars, the same eight offsets and kills in each pair). The camera's place and Mario's own place between hits do not reach the output |
| `ow_right`, `ow_up` | plain runs of 2,800 updates: Mario put at the top row's right end and walking right; put at the foot of the vine at x 238 and climbing (the shaft) | done |
| `tr_tier1C` | four rows in a row (25..19, 23..17 or 21..15, top-down and bottom-up), the ten sweeps, with and without the entry's star, first pass 1 or 2: 240 codes, **eight drops** | done, 240 of 240 |
| `pk_test`, `pk_A` | **the same code with the seesaw disturbed** (`structure.md`; `poke_trials.py seesaw`, trial file `struct/t_pk_A.txt`): three codes of `t_full_stand.txt`, each unchanged and with one poke of the seesaw's speed or angle at one update, all 60 drops, the seesaw's angle and speed kept per update (`fld/`); `BUILD=build/smm2_rrb6` | done, 3 of 3 and 126 of 126 (1,125 s on three jobs; 2026-12-04) |
| `mv_test`, `mv_dbg`, `mv_A` | **the smallest changes of a key** (`poke_trials.py moves`, `struct/t_mv_A.txt`): one star set to a neighbouring pen phase (clock one update, place 1 or 6 px), pairs, a star set onto another, a star set to itself; all 60 drops with the seesaw per update and the stars every 200 updates. `mv_dbg`: three trials to 12,270 with every star's place each update from 12,066 | done, 5 of 5, 3 of 3 and 126 of 126 (1,188 s; 2026-12-04) |
| `pr_A` | **changes of two stars made to cancel** (`structure.md`, "A tool-assisted key"; `poke_trials.py pairs`, `struct/t_pr_A.txt`): in the three codes of `mv_A`, 16 pairs of stars put one update apart on one path and then moved apart (clocks e, e + 1 to e - 1, e + 2 and to e - 2, e + 3), the twins, the single moves as controls, and three pairs exchanged; all 60 drops with the seesaw per update | done, 102 of 102 (1,100 s on three jobs; 2026-12-04); read by `pair_read.py pr_A` (`struct/pr_A_read.txt`) |
| `rl_A` | **how each of the 462 pen phases comes out at the release** (`poke_trials.py release`, `struct/t_rl_A.txt`): the 25 shaft stars of `D5.LR-RL.n1g1` set to other phases, 40 clock shifts and 30 trials off the family, to 12,420 | done, 71 of 71 (110 s; 2026-12-04) |

To read them: `.venv/bin/python -I levels/RRB-LMG-Q4G/tier_fit.py extracted/levels/RRB-LMG-Q4G/runs/tr_tier1A/trials.jsonl
extracted/levels/RRB-LMG-Q4G/runs/tr_nscan/trials.jsonl` (the table by star count, all drops), and `warp_code.py
score <trials.jsonl>` for single codes. Tier 1B (the blaster knocked off first; trial files
`scratch_spring/t_tier1B_auto.txt`, `t_tier1B_noauto.txt`, 100 codes each, for
`sh levels/RRB-LMG-Q4G/trialsB.sh tr_tier1B_auto <file> auto 3 12588`) was put off on 2026-12-03 because it adds
three stars to every code with row 25, which the table by star count says moves them away from the first drop; it
was queued on 2026-12-04 once the stored times pointed to the blaster-off machine (README, "Attack strategy").

## Poke entries and per-update fields (`build/smm2_rrb6`, 2026-12-04)

A warp list can hold **poke entries**: `N:P:<profile>:<serial, 0 for every one>:<hex offset>:<kind>:<value>` changes
one field of the live actors of that profile before update N: `f` adds to a float, `i` to an i32, `F` and `I` set
them (the seesaw is profile 24: speed +0x840, angle +0x844 with a copy at +0x848, 11,930,465 units a degree; a star
is 244: place +0x230/+0x234 with a copy at +0x310/+0x314, the place before at +0x304/+0x308, fall speed +0x240 with
a copy at +0x564). The tree mode treats them as any other entry. `LOCK_TRIAL_FIELDS="24:844,24:840"` with
`LOCK_TRIAL_FIELDS_OUT=<folder>` (it must exist) and `LOCK_TRIAL_FIELDS_FROM=<update>` writes those fields of the
first such actor after every update to `<folder>/<trial name>.fld` (`struct_seesaw.py fld_series`). A poke at N
changes the state that crossing events and field rows call N. The batch commands (repo root):

    LOCK_TRIAL_TREE=42 LOCK_TRIAL_FIELDS="24:844,24:840" LOCK_TRIAL_FIELDS_FROM=12000 LOCK_TRIAL_FIELDS_OUT=$PWD/extracted/levels/RRB-LMG-Q4G/runs/mv_A/fld \
      CROSS="95:x:3720,47:y:<192,95:vy:3.2,244:y:<256,95:x:3504,95:x:3600,244:y:<200" SNAP=162+244:12300:200:79 BUILD=build/smm2_rrb6 \
      nohup sh levels/RRB-LMG-Q4G/trials.sh mv_A extracted/levels/RRB-LMG-Q4G/struct/t_mv_A.txt 3 28100 > extracted/levels/RRB-LMG-Q4G/struct/mv_A.out 2>&1 &
    .venv/bin/python -I levels/RRB-LMG-Q4G/move_read.py mv_A        # likewise poke_read.py pk_A, release_read.py rl_A
    # pr_A: the same command with pr_A for mv_A and struct/t_pr_A.txt, made by
    #   poke_trials.py pairs <scratch_spring/t_full_stand.txt> N23.D5.LR.n,N27.D5.LR-RL.n,D5.LR-RL.n1g1 <runs/mv_A/trials.jsonl> 6
    .venv/bin/python -I levels/RRB-LMG-Q4G/pair_read.py pr_A
    .venv/bin/python -I levels/RRB-LMG-Q4G/back_reach.py            # no run: reads the fld/ of mv_A and pk_A

A trial keeps at most 1,024 crossing events and 4,096 snapshot entries (79 snapshots of 34 actors fit), and eight
crossing rules; `244:y:<200` and `244:y:<150` are a star's fall out of the pen and its arrival under it.

## Commands

    .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py plan "auto 25:219@1 25:221 25:223"       # the warp list of a code
    .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py run wp_X "auto kill@2210 25:219@2 ..."   # one plain run, then check
    .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py check wp_D_LR wp_kill_D                  # stars, pen, drops, kills
    .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py trials t.txt tier1                       # the tier as trial lines (also tierU5K)
    sh levels/RRB-LMG-Q4G/trials.sh tr_X t.txt 3 12870                                           # run them: three jobs, eight drops (default three drops)
    .venv/bin/python -I levels/RRB-LMG-Q4G/warp_code.py score extracted/levels/RRB-LMG-Q4G/runs/tr_X/trials.jsonl

Code syntax: `auto` (take the entry's star), `17:221@3` (gap row, column, pass), `17:223` (the next pass), `skip`,
`skip=3`, `kill@2210` (the knock-off: a pad press in a plain run, a jump entry in a trial, which needs
`BUILD=build/smm2_rrb3`), `8:19@12` (the eighth spring's block over gap row 19 at its turn 12). A place at pass 0 (`17:219@0`, row 17, columns
219 to 225) must come first and without `auto`.

## The first upload run in the game (2026-12-04)

The deleted first upload (TG3-PP3-W3G) runs as a title mod of its own, `extracted/levels/RRB-LMG-Q4G/title_mod_v1`.
The same entry pad lands Mario on the same spot, so the trial loop forks at 1,980 as for the live level:
`MOD=title_mod_v1 SNAP=162:11100:50:340 BUILD=build/smm2_rrb5 sh levels/RRB-LMG-Q4G/trials.sh <name> <file> <jobs> 26200`
with codes from `v1_code.py` (its header has the room's differences). Trial `a` (the entry's own star only) gives the
plain run `v1_full`'s 60 offsets drop for drop. `build/smm2_rrb5` is `smm2_rrb4` plus `LOCK_TRIAL_STOP_WIN=lo:hi`
(the early stop's window: 14:17 by default, 12:15 for this machine).

Measured so far (runs `v1_entry`, `v1_full`; the first ten codes of batch `v1a`):

- Ten springs in the even columns 218..236, bottom turns at 1,982, 1,977, 1,971, 1,966, 1,961, 1,955, 1,950, 1,945,
  1,939, 1,934 (+256 a pass). Row 17: lift 2,007, the star of (218, 18) appears 2,026 (the live level's row numbers).
- The floor of the waiting spot (235.506, 14.0) goes at 11,010 and the stars leave the pen then. In the pen a star
  turns every 33 updates and bounces every 42: period 462, as in the live level, so a pass later is another phase.
- A star's way to the pen (appearing to entering): (218, 18) 673 updates, (228, 26) 540 at passes 3, 10, 20 and 30
  alike, (218, 26) 708, (236, 26) 414, (226, 22) 561, (234, 18) 417.
- 60 drops from 11,347 to 28,028. 74 Goombas, fired 234, 235, 235, 212 updates apart in turn whatever the stars;
  from firing to x 232.5 takes 301 to 324 updates with one star, the last 48 or 49 of them on the conveyor always.
  The 14 Goombas without a drop are where two arrivals fall less than about 222 apart (the shortest stretch stored).
- Kills by the Goomba's offset (600 drops): at 12, 9 of 12; at 13, 18 of 23; at 14, 14 of 19; at 15, 21 of 21;
  none at 11 or 16.
- No star: 10 of 60 drops kill. One star: 8 to 16, another set of drops for each block and each pass. All offsets
  lie between +4 and +41. So this machine is chaotic as well, only in a narrower band: about one drop in five kills
  by chance (one in 15 in the live level).

- More stars (`v1a`, top-down sweeps on top of the entry's star): the first drop's Goomba comes at +24 or +25 with
  up to 9 stars in the pen, +19 with 13, +11 to +16 with 16 or 17, +17 with 21 and 25, +14 (a kill) with 29 and 31.
  Kills of 60: 14, 13, 14, 15, 13, 9, 11, 14, 13, 17 with 2, 3, 5, 9, 13, 17, 21, 25, 29, 31 stars; one of 17 stars
  a pass later, or from another block, gives 15 and 16, at other drops. Over the 24 codes 306 of 1,440 drops kill
  (21%): at offset 12, 50 of 65; at 13, 81 of 102; at 14, 91 of 108; at 15, 84 of 84; none at 11 (63) or 16 (62).
- The early stop here is `LOCK_TRIAL_STOP_MISS=1 LOCK_TRIAL_STOP_WIN=12:15`. Checked with the tree on 8 codes of
  `v1a` (`v1_stoptest`): 8 of 8 lines the same up to their end (11,424 after a missed first drop, 11,680 after the
  second).

**The room for a player** (from the course file; nothing of it walked yet). Places with a floor: gap rows 15 and 17
at the spring columns 218..234, rows 19 to 25 at 218..236. The only way between rows inside the room is the left
wall: donuts at (217, 16..26) to drop a row, vines at x 217 (rows 14..26) and x 218 (16..26) to climb. Rows 19 to
23 are closed on the right by hard blocks at x 237, row 17 by ground at (235..236, 17..18). Row 15 ends at the
pocket (235, 14), the waiting spot, on a dotted-line block that goes at 11,010; from there vines at x 235..238 lead
up the shaft (x 238) and through a one-way wall into row 25's right end. By the journey times a star runs right to
the wall on top of its block row, back along the whole row, and leaves over the donut at the left end into the pen
below; so in a top-down order, and by the shaft, the player meets none. There is no ladder in the middle (the live
version added one), so every row but the top and bottom ones is a dead end: a sweep there costs a walk back, or
goes out on every other column and back on the rest.

**Families of plain codes** (`v1_code.py fam:<route>`, `show <route>`; its header has the definitions): routes D
(up the left wall, then rows 25, 23, 21, 19), S (row 15, the shaft, row 25 right to left, 23, 21), T (row 17
first, then as S) and TD (row 17 first, then as D); each free row in four orders (LR, RL, and the two out-and-back
ones ZA and ZB); with and without the entry's star; each place at the first pass a player can make, for a fast and
a slow player and with or without one more pass let go at every row change (`MODEL` in the file: a guess, nothing
measured); cut after passes 29 to 33 and at the ends of whole rows. 174 + 239 + 2,995 + 2,844 = 6,252 codes. Run by
`sh levels/RRB-LMG-Q4G/v1_queue.sh S T D TD` (as `mx_queue.sh`, for this machine).

What a hit or a miss would say: a code of these that kills at all 60 drops is the maker's first code, and with it
how he starts, which rows he takes in which order and how he times a row change; the live room allows more (the
middle ladder), so that narrows the live level's guess and does not give it. A miss says less: the timing model
may be wrong, and three tries on his own clear check suggest his first code was awkward to enter.

**Stopped (2026-12-04).** The maker almost certainly drew each level's code separately at random. If each level's code is
its own random draw, the first code says nothing about the live one, and a family of plain codes has no claim on
either. What had run by then: `v1_S`, 174 codes, 163 kill at no drop and 11 at the first only; `v1_T`, 51 of 239,
38 and 13. None kills at the first two drops (at a drop in five by chance, about ten of the 225 would). `v1_D` and
`v1_TD` (5,839 codes) were never started. The measurements above stand as a record of that machine; the families,
`v1_queue.sh` and the timing model are not to be taken up again.
