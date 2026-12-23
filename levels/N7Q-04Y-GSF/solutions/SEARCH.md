# How the N7Q-04Y-GSF inputs were found: the search strategy

This is a technical account of how the two inputs in this folder were found: what was searched, why the obvious
search fails, which structure made the problem tractable, and how the CPU and GPU searches used it. Every figure is
from the project's own records: AGENTS.md, `gpu/README.md`, `gpu/results/estimate_inputs.md`, `gpu/solutions.txt` and
the headers of `locksteer.c`, `lastlap.c` and `gpu/lockgpu.cu`. All update numbers use the warp-approach numbering
(Mario arrives in the lock on update 468; the switch event is update 10105). On the real route everything is 459
updates later, and the lock only depends on when Mario arrives.

## 1. The problem as a search problem

Course N7Q-04Y-GSF ("Magikoopa Mania 3") shuts Mario in a cell above a note block for about 160 seconds. Sixteen
Magikoopas teleport around a 19 x 11 grid. At the end a switch makes dotted-line blocks and P-blocks solid. Eleven
bob-ombs have walked into dotted-line cells by then, and a Magikoopa touching one of them at that moment dies. The
goal pole opens only if 15 of the 16 die.

The only things the player controls are, in the hand-playable variant, whether Mario ducks on each of 160 note-block
bounces (one every 60 updates), and in the frame-exact variant also when each bounce happens. A normal NSMBU-style
bounce consumes one value from the area's random generator; a ducked bounce consumes none.

The search space is therefore:

- **Hand-playable:** 2^160 duck strings.
- **Frame-exact:** any sequence of bounce-draw updates whose spacing Mario can produce with swim presses (gaps of 57
  to 90 updates except 63, 68, 72, 74, 83 and 88, plus sums of them over ducked bounces).

The community video's estimate treats the outcome as 15 Magikoopas on random grid cells, C(207, 15), about 72 bits.
In the lean model, a random duck pattern leaves 0.80 Magikoopas in kill position on average (5.0% each); fifteen
of sixteen is about 5e-19 per pattern. Brute force is out of the question either way. The search succeeded because
the problem has structure that neither of those estimates uses.

## 2. The model the search runs on

None of the searches ran the game. They ran a lean model of the lock, `locksim.c` (with `locksim.py` as the
documented reference), built from decompiled v3.0.3 code and from logged recomp runs.

What the model contains:

- **The random stream.** The main area's `sead::Random` starts from the fixed default xorshift128 state
  [1, 0x6C078967, 0x714ACB41, 0x48077044] in every run, and nothing draws from it before Mario arrives. So every run
  reads the same sequence of values. Input does not change the values, only which reader gets which one: a normal
  bounce takes the next value and throws it away, which shifts everything after it by one.
- **Draw order within an update.** The bounce first, then three draws by another actor every 190 updates (from
  update 615), then Magikoopas 15 down to 0.
- **The Magikoopa cycle**, as a small state machine (attack wait, shot, post-shot, pre-pick, hidden, teleport), with
  each timer computed from its draw exactly as the game computes it. A cycle is about 230 updates, so a Magikoopa
  goes through roughly 40 cycles before the event.
- **Target picks.** x = 944 + (±16k) + (±8) + (8f − 4), y0 = 108 + (160f − 80), landing on the highest floor at or
  below y0. k is a per-Magikoopa counter that cycles 0..9 and advances on every pick. A target left of x = 816 is
  rejected and re-picked (four draws each time).
- **The kill rule.** At update 10105, a Magikoopa dies if it is visible and in contact with a parked bob-omb. The
  extended rule counts the bob-omb's own cell, the same row within 13 px, and cells (59,4) and (55,8). A Magikoopa
  that is hidden, became visible on 10104, or begins to vanish on 10105 itself survives.

`locksim.py --check` matched full recomp runs draw for draw (value and update number) for about 8,500 draws each.
`--check-free` matched a run with irregular, swim-timed bounces, so the model holds for any bounce timing: the only
input that matters is the list of updates on which a bounce draws. The C model is built with `-ffp-contract=off` and
the CUDA port with `--fmad=false`, so the float landing positions are bit-identical everywhere.

The kill rule is the weakest part of the model, because it was inferred from observed deaths rather than read from
code. It was corrected twice when the game disagreed (sections 7 and 9).

## 3. Why plain tree search fails

`locksearch.c` is the direct approach: a depth-first walk over every schedule of bounce draws from an all-duck
prefix. It re-simulates only what a changed draw affects and drops a branch once two Magikoopas are known to miss.
It runs at about 45 to 55 million nodes per second per core.

Its cost was measured by calibration rather than guessed. One series pretended more cells kill (75, 66 and 60
cells). Another kept the real 11 cells and asked for fewer kills (5, 6, 7, 8). Both curves steepen as the task gets
harder:

- In the cell series the cost grows like the 7th, then the 11th power of the per-Magikoopa odds.
- In the kill-count series each extra kill costs 2.8x, 3.7x, then 6.2x more.

Carried forward to 15 kills with 11 cells, this gives at least 5e16 to 4e17 nodes (30 to 250 core-years). If the
factors keep growing, it is thousands of core-years or more. The walk treats every pick as an independent 5% chance,
and with 16 such chances there is nothing to exploit.

## 4. The structure that makes it tractable

Three slow variables decide most of the outcome, and all three can be steered over many cycles.

### 4.1 The counter track (k)

A pick's chance of landing in a kill cell depends almost entirely on its counter k:

| k | Columns reachable | Kill chance per pick |
|---|---|---|
| 0 | 58 and 59 (three bob-omb cells) | about 15% on average |
| 6 | | 10% |
| 1, 5 | | 7.5% |
| 2 | | none |

The pick made right after each teleport is drawn but overwritten before use, so the picks that count advance k by
2 per cycle: 0, 2, 4, 6, 8, 0, ... A k = 8 pick is rejected about 27% of the time (target left of the grid). The
re-pick advances k once more and moves the Magikoopa to the odd track. Which track a Magikoopa is on, and where on
it, therefore depends on the whole history of draws it has received.

### 4.2 Timing

A Magikoopa only dies if it is visible at update 10105. That holds for certain only when its last pick falls in
9915..10016. Each cycle's length varies by about 13 updates (one sigma), and a bounce draw changes every later timer
draw of every Magikoopa. Over 40 cycles there is enough freedom to move each Magikoopa's phase so that a k = 0 pick
falls in that window.

### 4.3 Stream position

The stream is fixed, so whether a k = 0 pick hits is a fixed property of the stream index it starts at. The final
picks read increasing indices 4 to about 25 apart. The total number of bounce draws, and the choice of track, decide
which stretch of the stream they read.

The share of k = 0 picks that hit is about 10 to 13% near index 8040, 19% near 8160, and 20 to 22% near 8330..8440.
The average is misleading, because good indices come in bunches. A stand-in model (16 picks with gaps from the
measured distribution, exact dynamic programme) gives the chance that 15 of 16 can hit as a function of where the
first final pick starts:

- about 2e-11 near index 8164, where the search had been aiming;
- about 9e-10 near 8079, roughly 45 times better;
- 1e-9 to 2.5e-9 near 8316..8395, which is out of reach.

In the end every 14-kill and 15-kill ending used the same good indices between 8076 and 8228. The end game is a
fixed ladder of usable stream positions, not a fresh lottery for every input. The hand-playable solution's first
final pick starts at index 8081.

### 4.4 Duplicates

Most schedules that look different lead to states whose future is identical: exactly where a Magikoopa stands
beyond "kill cell or not, under water or not", or the value of a pick that was not rejected. `state_key()` hashes
only what still matters: per Magikoopa its phase, k, next-event update, under-water and kill-cell flags, and the
outcome class of a pending pick, plus the stream position and the timing since the last draw. On one test the same
30,000 hand-over states were exhausted in 1.65 million nodes instead of 346 million.

Draws whose values are never used (shot angles, the post-teleport pick, the periodic three) are also marked
irrelevant (`relevant()`). A bounce draw just before one of them is equivalent to one just after it, so the search
only branches at updates where a draw can change something.

## 5. The steering search (`locksteer.c`)

The CPU search has two stages.

### Stage 1: beam search with a steering score

A beam over bounce-draw schedules, one stage per 48 updates. A state's children are "no draw in this window" plus
"the next draw goes at update f", for every relevant f that the gap rules allow. Children are deduplicated per stage
by `state_key`, scored, and the best N are kept. N is 30,000 to 400,000.

The score is a sum of per-Magikoopa log-odds:

- **`score1x(a)`** is a log-probability that Magikoopa a ends as a kill. If its final pick is already made, it is
  the log of the chance that it is still visible at the event, or of the landing outcome. Otherwise it is the best,
  over each future cycle j, of `WK[k_j]` minus a timing penalty. `WK[k]` is the measured log-odds that a pick with
  counter k kills (−1.66 for k = 0, −9 for k = 2). The timing penalty is 2·(d / (AUTH·(j + 1)))², where d is how far
  the projected pick time falls outside the window `TP_MID ± TP_HALF`. Dividing by (j + 1) is the key idea: a pick
  many cycles away is penalised little for being off-window, because there is still time to steer it, and the
  allowance shrinks as the event nears. `AUTH` sets how much steering one cycle is worth (12 on the CPU, 20 on the
  GPU).
- **Aggregation:** the sum of the best 15, plus `W16` times the worst floored at −8. With W16 = 0, one Magikoopa may
  be given up for free.
- **Stream term:** `NW·(log dens(n̂) − log 0.16)`, where n̂ projects the stream index the final picks will read
  (draws so far, plus what each Magikoopa still draws before its planned final pick, plus bounce and periodic draws
  at the expected rate `RHO`). `dens` is a smoothed hit-share curve that rises to a target index `LOCK_TARGET_N` and
  falls after it. This term steers the total draw count towards the good stretch of the stream.

With 100,000 states, stage 1 lines up all 16 Magikoopas on the k = 0 track, with good timing, and aimed at the
target stream position, in under three minutes.

### Stage 2: exhaustive walk of the last stretch

From each of the best hand-over states (update 9500), `walk()` enumerates every schedule of the remaining 600 or so
updates depth-first, with a transposition table on `state_key`. Branches are pruned by two rules:

- **Missed picks:** a final pick (from update 9846 on) that lands outside the kill zone, a pick after 10021, or a
  teleport into a non-kill position marks that Magikoopa as missed. Two misses end the branch, since only one
  Magikoopa may survive.
- **Below SMIN:** a Magikoopa whose score has fallen below `SMIN` counts as bad. Two bad Magikoopas end the branch.

Every reported solution is re-simulated from the start, update by update, by an independent routine (`kills_for`).
It is then checked with `locksim.py --skips` and run in the recomp.

### The frame-exact solution (2026-11-11)

With the target at index 8160 to 8174, hundreds of rounds reached at most 11 Magikoopas locked in. After the
stream-capacity analysis (section 4.3) the target moved to 8091. The settings were `LOCK_TARGET_N=8091`, rho 0.0060,
the extended kill rule, a beam of 30,000 and hand-over at 9500. One test round reached 13 locked, and 8 rounds on the
PC produced 5 solutions, two of them distinct. Each killed 15, 12 of them in a bob-omb's own cell. The one
that was run (`draws.txt`: 104 drawing bounces, 34 ducks, 111 swim taps) killed all 16 in the game.

Calibration before that, with pretend extra kill cells, showed that solutions per round scale roughly with the 15th
power of the per-pick hit rate. That is why a few points of hit rate from the stream position mattered so much.

## 6. The hand-playable variant: why the CPU was not enough

The aim was an input a person can enter: plain bounces 60 updates apart, duck or not. Timing measurements
(run `duckwin`) set the rule: a bounce draws unless DOWN is held on at least one of the 7 updates from contact to
contact + 6.

With `LOCK_DUCK_ONLY=1`, bounce draws can only fall on updates 563 + 60k. That removes most of the steering freedom.
Stage 1 still lines states up well (400,000 states, about 33,000 within 3 of the best score at 9500). But only about
2,000 branches per round reached the final picks, against 16 million for timed bounces. 144 Mac rounds found
nothing.

## 7. The GPU search (`gpu/lockgpu.cu`)

The same idea, rebuilt as a breadth-first frontier search on an RTX 3080 Ti.

**Shape.** The input is 160 binary choices, so each stage takes every state at bounce k to bounce k + 1: two
children (draw or duck), each simulated through the 60 updates of the interval, one GPU thread per parent.

**State.** The search state is 92 bytes. Per Magikoopa it holds the next event, phase, counter and the few bits its
future depends on. It also holds the stream position and the 160-bit history, so a winning state prints its own
input. Float landing positions are computed by the full model's code at pick time and then reduced to their outcome
class.

**Selection.** When more children survive than fit (cap about 40 million states, set by the card's memory), a
sample of children gives a score threshold and only children above it are written. Duplicates are removed through a
GPU hash table (atomicCAS, linear probing) on `state_key`. The score is locksteer's `score()` with GPU settings:
`auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32 rho=0.0102 tgt=8091`. From update 9500 the stage-2 drop rules apply inside
the same breadth-first pass.

**Throughput.** 26 million children per second, against 0.25 million on one Mac core. The beam carried to update
9500 is 38 million states, against 400,000 on the CPU. A whole run delivers about 2.4 million branches to the
final picks, against about 1,100 per CPU round. A wider frontier helps more than in proportion: 4 million states
left 41,000 at bounce 154, 40 million left 2.2 million.

**Diversity: islands, not seeds.** Twenty-one whole runs with seeds 1 to 20 all ended with the same population and
an empty frontier after bounce 156. Seed noise does not change which states a deterministic score keeps. What does
work is splitting: run one 40-million-state beam to bounce 120 (about 5.5 minutes), deal its states into 256 parts by
key, and finish each part as its own 40-million-state beam (47 to 59 s per part). Each part gets the whole frontier
budget for a slice of the population, so the 256 parts together explore far more endings than one beam can. A
later rerun with seed 2 and score noise 0.4 confirmed this: about two thirds of its 14-kill endings repeated seed 1's.

### What made the difference, in order

1. **Loosening the below-SMIN rule.** Under the CPU rule (drop at two bad), the funnel per part ran from 38.1 million
   states at bounce 149 to 20,775 after bounce 155 and 0.61 after bounce 156. Replays of dumped states showed why:
   a missed final pick is permanent, but a Magikoopa below SMIN at 9500..9700 often comes back on track and hits.
   With separate limits (`slack=1`: three missed picks to report near misses; `maxbad=6` for below-SMIN), the yield
   of 14-kill endings rose about tenfold on the same parts. Limits of 6 and 16 gave identical results, so 6 was
   kept.
2. **The first candidate fixed the kill rule.** After about 2.8 GPU-hours with the looser rule the search reported a
   15. In the game it gave 14 (run `hand1`): a Magikoopa whose next pick (the start of its vanish) fell on update
   10105 itself survived. The model had counted it. The rule was corrected in all three models, the bit-exactness
   checks were re-run, and the boundary was pinned down by a further game run (`b10106`: a pick due on 10106 still
   dies).
3. **Why 14s did not become 15s.** Two populations (8.7 GPU-hours) produced about 105 distinct real 14-kill endings
   and no 15. Replaying every printed one showed that the 188 survivors fall into three groups. 60% were visible on
   k = 0 but read a bad stream index. 22% had picked too early (final pick at 9846..9881) and were hidden again at
   the event. 17% were off the k = 0 track. Six endings had 15 or 16 of 16 final picks hit and still killed only 14,
   through early vanishing alone.
4. **Moving the timing window.** The score charged nothing for a predicted final pick in 9905..9995, but a pick
   is certain to be visible only from 9915. On the same 8 parts, the number of 13-kill endings depended on the
   window's early edge:

   | Window | 13-kill endings |
   |---|---|
   | 9905..9995 | 61 |
   | 9915..9995 | 78 |
   | 9925..9995 | 94 |

   Moving the late edge did nothing measurable. About half the endings were new with each window, so each window
   also explored a partly new population.
5. **The solution.** The first part tried with the window 9935..9995 (`tpmid=9965 tphalf=30`, part 8 of 256) ended
   with 4 endings at 13 kills, 1 at 14 and 1 at 15. The 15 is `hand_ducks.txt`: 71 normal bounces and 89 ducks. In
   the game (run `hand2`) every bounce draw fell on its planned update, all 8,273 lock draws matched the model, and
   the fifteen predicted Magikoopas died, four of them through the wider kill zone. There was no spare.

Cost: about 10.5 GPU-hours of search after the below-SMIN rule was loosened, and roughly 17 including the earlier
runs.

## 8. Estimating, and how the estimates fared

Two independent estimates of how rare a 15 is relative to a 14 were made while the search ran:

- **From the GPU's own counts** under a loose diagnostic rule (12 kills: 2,108; 13: 140; 14: 3; 15: 0), about 1 in
  50 to 1 in 90. That is far rarer than the 1 in 17 that independent picks at 30% would give: the tail thins faster
  than independence predicts.
- **From `lastlap.c balance`.** It takes the 44 real 14-kill endings, counts the moves of one or two timers by 1 to
  8 updates that turn a 14 into a 15, and counts the reverse moves. The ratio of 15s to 14s follows from detailed
  balance: about 1 in 72, 95% range 1 in 40 to 1 in 200. The method reproduced direct counts at 10, 11 and 12 kills.

`lastlap` also showed that a real 14 is an isolated point. Moving all 16 timers by up to 2 updates at update 9600
gives the same kill distribution as any other state (mean 3, nothing above 11 in 4.7 million endings). A 15
therefore cannot be found by locally perturbing a 14: a bounce shifts the stream for every Magikoopa at once, and
the only way to a 15 is to keep generating fresh endings.

The forecasts were 4 to 7 GPU-hours (range 1.5 to 30), then 7 to 13 per solution once reruns started repeating
endings. The solution came at about 10.5. It was found with a timing window that no estimate covered, in the first
part tried, so its arrival says little about the rates themselves. The window tests do suggest that those rates had
been held down by a window that began too early.

## 9. How the model was kept honest

The search is only as good as its agreement with the game. The checks:

| Check | Result |
|---|---|
| `locksim.py --check` against full recomp runs (no-duck, random, swim-timed, planned schedules) | Draw for draw, value and update number, about 8,300 to 8,500 draws per run |
| CUDA port against `locksim.c`, 1,000,000 random schedules, the whole 520-byte state at the event | Identical; same record hash from clang on the PC and the Mac |
| 92-byte compact state against the full model at each of the 160 bounces (20,000 patterns, three settings) | 0 mismatches in state, key, score or kill counts |
| `state_key` and `score` on the GPU against the CPU, 30,000 dumped hand-over states | Identical |
| 809,070 dumped GPU states replayed on the CPU | Same masks, stream position and kill count |
| Every reported input | Re-simulated on the host, then `locksim.py --skips`, then a recomp run |

These checks prove agreement with `locksim.c`, not with the game. The kill rule was the one place they disagreed,
and only game runs exposed it:

- Run `plan1` killed 8 where the model said 5, which led to the extended zone.
- Run `hand1` killed 14 where the model said 15, which led to the vanish-on-the-event-update rule.
- Run `b10106` pinned the exact boundary.

The rule is still empirical. The successful run relied on positions at the edge of the observed zone (16.8 px in
cell (59,4), 12.1 px beside the bob-omb in (53,2)), and the game killed them.

## 10. Summary

| Stage | Tool | Key idea | Outcome |
|---|---|---|---|
| Model | `locksim.c`/`.py` | Fixed stream; input only reassigns values; 16 timer state machines | Matches the game draw for draw |
| Brute force | `locksearch.c` | DFS with pruning at two misses | Calibrated at 30 to 250+ core-years |
| Steering | `locksteer.c` stage 1 | Beam on a score over the k-track, timing slack shrinking with 1/(j+1), and stream position | All 16 lined up in minutes |
| End game | `locksteer.c` stage 2 | Exhaustive walk with transposition table and miss pruning | 13 to 15 locked |
| Stream target | capacity DP | Aim the final picks at a stretch where 15 well-spaced hits exist (8091, not 8164) | Frame-exact solution in 8 rounds |
| Hand-playable | `gpu/lockgpu.cu` | 2-way frontier, 40M states, islands by splitting, loosened recoverable-failure limit, corrected kill rule, timing window 9935..9995 | 15/15 duck-only input after about 10.5 GPU-hours |

The video's estimate fails for a structural reason rather than through computing power. The random stream is
fixed, each Magikoopa carries slow state (counter track and cycle phase) that can be steered over about 40 cycles,
and the last picks can be aimed at a stretch of the stream where 15 well-spaced hits exist. After steering, the
GPU turned up a new 14-kill ending every 5 to 9 minutes (7 to 13 per GPU-hour once reruns began repeating
endings), and a 15 is about one in 72 of those.

## What is not established

- Neither input has been run on a console or played by a person. Everything above is in smm2recomp (game code
  v3.0.3, title-screen course mode).
- The kill rule is inferred from observed deaths, not from the game's collision code.
- The 1-in-72 ratio rests on 44 endings, three of which carry 65% of it. The GPU-hour figures come from one search
  that ended at its first solution, so they are wide.
