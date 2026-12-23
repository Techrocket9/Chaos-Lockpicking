# Numbers for a time-to-solution estimate (duck-or-not search, GPU)

Written 2026-11-12 01:10, last section added 05:10. Replaces the interim version of 2026-11-11 22:10.
**The one input reported with 15 kills (04:55, section 10) gave 14 in the game; the kill rule was corrected
(section 11). No input with 15 kills under the corrected rule has been found.**

Runs these numbers come from (all: n = 40,000,000, split at bounce 120 into 256 parts, target 8091, extended kill rule):

| Run | Parts | Drop rule (missed final picks / Magikoopas below smin) | Seconds per part | Output |
|---|---|---|---|---|
| `islands_120_256` | 0..255 | more than 2 / more than 2 | 47.3 | `islands_120_256.txt` |
| `diag_slack1` | 8..23 | more than 2 / more than 2 | 48.9 | `q_diag_slack1.txt`, `diag_slack1_states.txt` |
| `diag_slack3` | 8..23 | more than 4 / more than 4 | 54.2 | `q_diag_slack3.txt`, `diag_slack3_states.txt` |

A missed final pick always puts that Magikoopa below smin, so "below smin" counts the missed ones plus those that
are off the k = 0 track or its timing at that moment. The second kind can recover. Every dumped state was replayed
on the CPU with the full model: 0 of 809,070 records disagree with the GPU's masks, stream position or kill count.

States at the event come in pairs that differ only in a late bounce nothing reads. A "world" below is one set of
final picks.

## 1. Funnel, per part

| Kept after bounce | Normal rule | Loose rule (4 / 4) |
|---|---|---|
| 149 (first with the rules on) | 38.1 million, the cap cut 25% of what the rules left | 38.1 million, cap cut 50% |
| 150 | 38.1 million, cap cut 30% | 38.1 million, cap cut 50% |
| 151 | 24.5 million | 38.2 million, cap cut 41% |
| 152 | 1.78 million | 21.1 million |
| 153 | 1.27 million | 23.5 million |
| 154 | 1.23 million | 30.3 million |
| 155 | 20,775 | 3.10 million |
| 156 | 0.61 | 1,253 |
| 157 | 0.06 | 229 |
| 158 | 0.02 | 141 |
| at the event (states) | 0.04 | 281 |

The cap never binds after bounce 151 under either rule.

## 2. Failures carried and picks still to come

Normal rule, 16 parts (`diag_slack1`), states alive after bounce 155 (342,208, scaled from a 1-in-64 sample):

| | 0 | 1 | 2 |
|---|---|---|---|
| Magikoopas below smin (missed or off track) | 0.3% | 8.7% | 91.0% |
| of which missed final picks | 8.0% | 46.4% | 45.7% |

Final picks still to come at that point (Magikoopas with no failure and no final pick yet): 8: 1%, 9: 4%, 10: 12%,
11: 26%, 12: 30%, 13: 21%, 14: 6%. So nine states in ten enter the final picks with their whole allowance used and
about twelve picks to go that must all hit.

States that would pass the real rule there (at most one failure): 30,656 of the 342,208 (9%), with 8 to 15 picks to
come (mode 12).

Alive after bounce 156, normal rule: 9 states in 16 parts; 8 carry two failures and 1 carries one; picks to come
2, 2, 2, 3, 3, 4, 5, 6, 10. After bounce 157: 1 (the 14-kill world).

Loose rule, after bounce 156 (20,053 states in 16 parts): below smin 2: 0.4%, 3: 8.7%, 4: 90.8%; picks to come
0: 2%, 1: 14%, 2: 29%, 3: 24%, 4: 17%, 5: 9%, 6 or more: 5%. Full tables in `diag_slack3_states.txt`.

## 3. Tail by kill count (loose rule, parts 8..23)

| Kills at the event | States | Worlds | Ratio to the row above |
|---|---|---|---|
| 12 | 4,216 | 2,108 | |
| 13 | 280 | 140 | 1 in 15.1 |
| 14 | 6 | 3 | 1 in 47 |
| 15 | 0 | 0 | |

The rows are not like for like: a 12-kill state has four dead-certain failures and so no room for a Magikoopa that
is off track for a while, a 13-kill state has room for one, a 14-kill state for two. Split by the most Magikoopas
below smin at any one time:

| Kills | most = kills' own failures | one more | two more |
|---|---|---|---|
| 13 (states) | 110 | 170 | not allowed |
| 14 (states) | 2 | 2 | 2 |

Like for like (no spare room): 12 → 13 is 1 in 38, 13 → 14 is 1 in 55 (one world).
A binomial tail fitted to 1 in 38 predicts 1 in 55 for the next step and **1 in 88 for 14 → 15**.

The same 16 parts under the normal rule gave one 14-kill world; under the loose rule three (that one and two the
normal rule had dropped because three or four Magikoopas were below smin for a while around updates 9503..9669).

## 4. Hit rate of final picks

Over every branch simulated (not selected on the outcome; a branch only reaches pick n if it survived to it):

| Order on the branch | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | all |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Loose rule (3.6e9 picks) | .169 | .178 | .182 | .214 | .251 | .233 | .198 | .210 | .223 | .246 | .299 | .323 | .265 | .233 | .228 | .200 | .193 |
| Normal rule (8.9e7 picks) | .173 | .174 | .158 | .179 | .233 | .244 | .189 | .198 | .203 | .233 | .366 | .357 | .226 | .286 | (5/12) | (1/4) | .173 |

Other failures counted on the same branches (loose rule): 20.1 million landings that were bad or too late, 0.95
million final picks left of the grid, 2,391 picks after update 10021.

Selected on the outcome, for comparison: states alive after bounce 156 (loose rule) 0.726; 12-kill states 0.772;
13-kill 0.831; 14-kill 0.875.

## 5. Stream index of the first final pick

Target 8091 puts it at 8071..8124, mean 8095. Share of states by index, loose rule:

| Index | after 155 | after 156 | at the event (12+ kills) |
|---|---|---|---|
| 8094 | 9.0% | 13.1% | 11.4% |
| 8098 | 7.9% | 13.1% | 15.8% |
| 8103 | 5.3% | 10.9% | 12.9% |
| 8087 | 4.9% | 6.4% | 3.8% |
| 8109 | 4.7% | 4.6% | 5.3% |
| 8081 | 3.0% | 4.0% | 3.5% |
| 8088..8093, 8095 (each) | about 2.9% | about 1.7% | about 1.6% |

13-kill states: 8094 19%, 8098 19%, 8103 14%. The seven 14-kill worlds: 8070, 8076, 8087, 8087, 8094, 8098, 8103.

## 6. The 14-kill worlds (seven so far)

Five from the 256 parts under the normal rule, two more from parts 8..23 under the loose rule. Inputs and replays
are in `near_14_worlds.txt`. None is beaten by any of the 16 patterns of bounces 156..159.

| World | Part | First pick index | What fails |
|---|---|---|---|
| 1 | 18 | 8087 | two missed picks (k = 0, cells (58,7) and (59,11)) |
| 2 | 89 | 8070 | two missed picks (k = 0, (59,2) and (58,2)) |
| 3 | 136 | 8076 | two missed picks (k = 0, (58,2) and (58,9)) |
| 4 | 185 | 8103 | two missed picks (one k = 0 at (59,1), one off track at k = 2) |
| 5 | 231 | 8087 | **all 16 final picks hit**; two Magikoopas picked early (9862, 9878), cycled again and are hidden at the event |
| S1 | 8..23 | 8098 | two missed picks (k = 0, both (58,7)) |
| S2 | 8..23 | 8094 | two missed picks, both off track (k = 2 and k = 6) |

## 7. Estimate

- 14-kill worlds per part: normal rule 5 in 256 = 0.020 (95% range 0.006 to 0.046); loose rule 3 in 16 = 0.19
  (0.04 to 0.55).
- 15 per 14: about 1 in 50 to 1 in 90 (the last observed ratio, or the binomial tail of section 3). The interim
  note assumed 1 in 11 to 1 in 17 from a 30 to 40% hit rate; the measured tail is much thinner than that.
- Normal rule: one 15 per 2,600 to 4,600 parts, **34 to 60 GPU-hours**.
- Loose rule on below-smin (4): one per about 270 to 470 parts at 54 s, **4 to 7 GPU-hours**, and with only three
  14-kill worlds behind the rate the honest range is about 1.5 to 30 hours.

Not measured: how much later batches overlap earlier ones.

## 8. How far to loosen the below-smin limit (added 01:45)

Parts 8..15, at most three missed final picks, counted at the event (`q_lim_bad6.txt`, `q_lim_bad16.txt`; limit 4
is `q_diag_slack3.txt`):

| Below-smin limit | 13-kill states | per part | 14-kill states | Seconds per part | Cap binds at bounces |
|---|---|---|---|---|---|
| 4 | 144 | 16 18 18 24 14 12 26 16 | 4 | 54.3 | 149..151 |
| 6 | 192 | 22 22 22 34 16 18 30 28 | 4 | 57.5 | 149..154 |
| 16 (no limit) | 192 | the same as limit 6 | 4 | 58.0 | 149..154 |

Limit 6 finds a third more 13-kill states, more in every part, for 6% more time; no limit at all finds exactly
the same ones, so the extra cuts by the cap at bounces 152..154 cost nothing. The four 14-kill states are the same
two worlds in all three. The search now runs with limit 6. For a 15 the gain is somewhere between nothing and a
third: a 15-kill state has only one final failure, so limit 4 already left it three spare slots.

Target 8079 under the normal rule, 16 parts (`q_tgt8079.txt`): 9,833 states after bounce 155 per part against
21,082 at 8091, but the same 0.56 after bounce 156, nothing at the event. Too few states to rank targets, which is
why the remaining target tests use the loose rule and count 12- and 13-kill states.

## 9. Stream targets under the loose rule (added 02:10)

Parts 8..11, drop at more than 4 missed picks or more than 4 below smin, counted at the event
(`q_t2_8085.txt`, `q_t2_8097.txt`, `q_t2_8103.txt`; 8091 is `q_diag_slack3.txt`):

| Target | 12-kill states (per part) | 13-kill states | 14-kill states | Mean first-pick index after bounce 155 |
|---|---|---|---|---|
| 8085 | 972 (222 264 292 194) | 76 | 0 | 8088 |
| 8091 | 1,136 (244 276 314 302) | 76 | 4 | 8095 |
| 8097 | 494 (82 124 134 154) | 36 | 2 | 8099 |
| 8103 | 456 (90 108 144 114) | 34 | 0 | 8103 |

8091 and 8085 are level; 8097 and 8103 give half as many. Moving the target later does shift the first final pick
(to 8099 and 8103 on average) but does not concentrate states on the favourable indices 8094, 8098 and 8103: each of
those stays at 6 to 8% of the states. The search stays at 8091.

## 10. The search under the loosened rule (added 05:00, corrected 05:15)

`q_m1_bad6_a.txt`: parts 24..195 (172 parts) of the same population, drop at more than 2 missed final picks or more
than 6 below smin, 10,150 s (59.0 s per part, 38.3 million children per second). It stopped itself after part 195
on a reported solution. **These counts are under the old kill rule**, which counted a Magikoopa whose pick is due
on the event update (section 11):

| Kills at the event (old rule) | States | Worlds | Per part |
|---|---|---|---|
| 13 (not searched for; survives only by accident under this rule) | 2 | 1 | |
| 14 | 166 | 83 | 0.48 |
| 15 | 2 | 1 | 0.0058 |

- The reported 15: first final pick at stream index 8087, 15 of 16 final picks hit, at most 4 Magikoopas below smin
  at one time (so the old limit of 2 would have dropped it). In the game: 14.
- All 168 reported states replay identically in the host re-simulation (old rule on both sides).
- The first 40 reported 14-kill states (parts 28..66) are listed with their draws in the output; the other 126
  were counted but not printed (`maxsol=40`).

## 11. The kill-rule correction and what it does to the numbers (added 05:15)

Game run `hand1` of the reported 15: 14 dead. The three wider-zone kills all happened; Magikoopa 6 lived in a
bob-omb cell because its phase was pre-pick with the pick due on update 10105 itself. Rule added everywhere
(`kill_cell_rule`, `c_kills`): pre-pick with the pick due at or before 10105 is not killable; and the search now
counts such a Magikoopa as a missed final pick as soon as that pick is scheduled. Due at 10107 died in the game;
due at 10106 has not been seen, and a reported `SOLUTION` says how many of its kills are that case.

Re-scored with the corrected rule (`analyze draws`):

| Inputs | Old rule | Corrected rule |
|---|---|---|
| the reported 15 (and its twin with the last bounce drawn) | 15 | 14 |
| the 40 printed 14-kill states of `q_m1_bad6_a` (20 worlds) | 14 | 36 states (18 worlds) 14, 4 states (2 worlds) 13 |
| the seven 14-kill worlds of section 6 | 14 | 14, all seven |

- So about nine in ten reported 14s are real. Real 14-kill worlds in parts 24..195: about 76 (75 of the 83, plus
  the reported 15), 0.44 per part.
- Real 15s so far under the loosened rule: none in 188 parts (24..195 at limit 6, and 8..23 at limit 4, where the
  old rule reported no 15 either; the old rule can only count too many). That is 3.0 GPU-hours.
- With 15 per 14 at 1 in 50 to 1 in 90 (section 7), about 79 real 14-kill worlds make 0.9 to 1.6 expected 15s. Seeing
  none has a chance of 20 to 40%, so the rate estimate stands: one real 15 per 110 to 200 parts (2 to 3.5 GPU-hours
  from any point), and the honest range stays wide. With no event at all the data only bound the rate from above:
  fewer than one per 63 parts (95%).
- The tail ratios of section 3 were measured under the old rule. The correction removes about a tenth of the
  states at each kill count, so the ratios should hold; this has not been re-measured.

## 12. The first population is finished (added 06:45)

`q_m5_p196.txt` (parts 196..255, 3,756 s), `q_m5_p0.txt` (0..7, 786 s) and `q_m5_p16.txt` (16..23, 786 s), all with
`lockgpu4` (corrected kill rule), at most 2 missed final picks and at most 6 below smin. Every reported state
replays identically in the host re-simulation.

| Parts | 14-kill states | Worlds (inputs that differ before the last bounce) | Per part | 15 |
|---|---|---|---|---|
| 196..255 | 40 | 20 | 0.33 | 0 |
| 0..7 | 4 | 2 | 0.25 | 0 |
| 16..23 | 2 | 1 | 0.12 | 0 |
| together, 76 parts | 46 | 23 | 0.30 | 0 |

- With parts 24..195 (section 10) and 8..15 (`q_lim_bad6.txt`, a rule at least as loose, old kill rule, two 14-kill
  worlds and no 15) every one of the 256 parts of the seed-1, split-120 population has now been searched under the
  loosened rule: 16,270 s, 4.5 GPU-hours. Real 14-kill worlds: about 100. Real 15s: none.
- 0.30 worlds per part here against 0.44 in parts 24..195. Not explained. Chance alone gives a gap this large
  about one time in 15 (23 of 99 worlds in 76 of 248 parts); the parts and the program version both differ.
- At 15 per 14 of 1 in 50 to 1 in 90, about 100 worlds make 1.1 to 2.0 expected 15s. The chance of none is 14 to
  33%. The ratio is therefore more likely at or beyond its unfavourable end. For what remains, at 0.30 to 0.44
  worlds per part: one real 15 per 110 to 300 parts (2 to 5 GPU-hours) if the ratio is inside the measured range,
  more if it is not. From zero events alone: fewer than one real 15 per 85 parts (95%), which is 1.4 GPU-hours; no
  lower bound.
- Of the 23 worlds, 4 have one kill that is a Magikoopa in pre-pick with its pick due on update 10106 (the boundary
  the game had not shown). So roughly one candidate in six leans on it. `boundary_10106_test.txt` holds one of
  those 14-kill inputs. **Settled in the game (run `b10106`, real route, reported by the main session at about
  07:30):** counter 14/15, Magikoopa 8 (pick due 10106) died, survivors m7 and m15 as predicted, all four
  wider-zone kills happened, 8,296 draws matched. The kill rule stays as it is; no model change.
- Strict (own-cell) kills among the 23: 9 to 13; wider-zone kills 1 to 5.
- Next: `m2_seed2_j04` (seed 2, score noise 0.4 in the shared beam) from 06:35, about 4.3 hours. How much its
  population overlaps the first one has not been measured.

## 13. Seed 2 repeats seed 1; split 130 stopped (added 11:25)

`q_m2_seed2_j04.txt`: seed 2, score noise 0.4 in the shared beam, all 256 parts, 14,957 s (4.15 h), corrected
kill rule. 182 14-kill states (91 worlds, 0.36 per part), two 13-kill states, no 15. All replay in the host
re-simulation.

- **It is largely the same population.** Parts are dealt by state key, and 13 of the 20 worlds it printed are
  inputs seed 1 had already printed, in the same part numbers. In the 16 parts both runs printed in full (0..7,
  16..23) seed 1 has 3 worlds and seed 2 has the same 3 plus 2 more. So about a third of seed 2's worlds are new
  (small sample), about 30. The shared 40-million beam keeps the same top states whatever the seed, even with noise
  0.4; this is the same thing the 21 whole runs showed.
- Distinct real 14-kill worlds so far: about 130. Real 15s: none, in 8.7 GPU-hours under the loosened rule. At 1 in
  50 to 1 in 90 that was 1.5 to 2.7 expected; chance of none 7 to 23%. From zero events: fewer than one 15 per 44
  14-kill worlds (95%).
- `q_m3_split130_stopped.txt`: split at bounce 130, stopped by hand after 50 parts (0.6 h): 6 worlds, 0.12 per part
  at 36 s per part, against 0.30 to 0.44 per part at 59 s for split 120. A later split means the 256-fold widening
  starts later, so it searches a subset; it was not worth its remaining 2 hours.
- Other targets, from the small runs of section 8 (parts 8..11, 5 or 6 printed inputs each): target 8085 shares 3
  of 5 with 8091; 8097 shares 1 of 5; 8103 shares 0 of 6. So 8097 and 8103 are mostly new populations, at about
  half the yield (36 and 34 13-kill states against 76). Not run in full.
- Running now: split at bounce 110 (`m4_split110`, from 11:20, about 100 s per part, 7 h). It widens the beam
  256-fold from about bounce 118 instead of 128, so it should contain most of what split 120 found plus states
  the 40-million cut dropped between bounces 110 and 120. Its yield of new worlds is not known yet.
- Rate of new 14-kill worlds now: roughly 8 to 15 per GPU-hour (seed rerun: 0.36 per part, a third new; target
  8097: half yield, mostly new). At 1 in 90 that is 6 to 11 GPU-hours per real 15; the data allow worse.

## 14. Units: states, worlds, endings (added 11:45, after the main session's replay of every printed input)

Three units have been used and the earlier sections mix the first two:

- **State**: what the program counts ("distinct states at update 10105"). A draw at bounce 159 changes the stream
  position and so the state, but nothing else.
- **World** (sections 6 to 13): inputs that differ before the last bounce, states / 2.
- **Ending**: inputs that differ before bounce 158. Bounce 158 (update 10043) is too late to move anyone, and in
  about a third of the worlds the draw there changes no kill either, so those worlds come in pairs.

Measured on the printed inputs: 46 states = 23 worlds = 20 endings (`q_m5_*`), 40 = 20 = 16 (seed 2), 42 = 22 = 18
(`q_m1_bad6_a`, old rule). So an ending is about 2.3 to 2.5 states, 0.85 of a world.

| Run | States | Endings (measured where all were printed, else states / 2.4) |
|---|---|---|
| seed 1, parts 24..195 (old rule, nine in ten real) | 168 | about 63 real |
| seed 1, parts 196..255, 0..7, 16..23 | 46 | 20 |
| seed 1, parts 8..15 (old rule) | 4 | about 2 |
| seed 2, all parts | 182 | about 75, of which 11 of the 16 printed are seed-1 endings: 15 to 25 new |
| split 130, 50 parts | 12 | 5, of which 4 new |
| together | | **about 105 distinct real endings; 47 of them printed** |

- The main session's count of 45 endings in 110 strings is the printed ones only (`maxsol=40` cut the listings of
  the two long runs), so it is not the total. From now on runs use `maxsol=400` or more.
- The ratio of 15s to 14s (1 in 50 to 1 in 90, section 7) is a ratio of state counts at neighbouring kill numbers,
  so it carries over to endings if the pairing does not depend on the kill count (not checked). It rests on 3
  worlds with 14 kills, which may be 2 endings; its own uncertainty is at least a factor of 3 either way.
- Expected real 15s so far: 105 / 50 to 105 / 90 = 1.2 to 2.1. Chance of none: 12 to 31% (section 13 said 7 to 23%
  from 130 worlds). From zero events: fewer than one 15 per 35 endings (95%).
- Rate of new endings, replacing the last line of section 13: about 7 to 13 per GPU-hour.

## 15. Where the survivors come from, and the timing window (added 11:45)

The main session replayed the printed 14-kill inputs (188 survivors): 60% visible on the k = 0 track with a pick
that read a bad index, 22% hidden at the event because the final pick came too early (picks at 9846..9881), 17%
off the track. Six endings had 15 or 16 of 16 final picks hit and still 14 kills, through early vanishing only.

What the score does about timing now (`score1x`):
- Before the pick: no penalty for a predicted pick time in `TP_MID` +- `TP_HALF` = 9905..9995, outside it
  2 (d / (20 (j + 1)))^2 for a pick j cycles ahead. So 9890 costs 1.1 and 9880 costs 3.1 for the next pick.
- After the pick: log of (169 - (10105 - enter)) / 58, a straight-line stand-in for the chance of still being
  visible. The real chance is the tail of a sum of two uniform waits, so the line is too generous to early picks:
  pick at 9870 0.35 against 0.25, at 9860 0.18 against 0.07, at 9855 0.10 against 0.02.
- A pick is certain to be visible and in time for 9915 <= T <= 10006 (in time at all up to 10021). The window in
  use is centred 10 updates early: it charges nothing for 9905..9914 and charges for 9996..10006.

Test running (`pc/queue5.cmd`, parts 8..15, at most 3 missed picks, 13 and 14 kills reported): the window as it
is, 9915..10005 (`tpmid=9960`), and 9915..9995 (`tpmid=9955 tphalf=40`). The exact visibility curve needs a rebuild
and is not in this test.

## 16. Timing-window test (added 12:25)

Parts 8..15 of the seed-1, split-120 population, `lockgpu4`, at most 3 missed final picks and 6 below smin,
13.3 minutes each (`q_ab_base.txt`, `q_ab_mid9960.txt`, `q_ab_early.txt`):

| Window (no charge for a predicted pick inside it) | 13-kill states | 13-kill endings | 14-kill endings | Endings also found by the old window |
|---|---|---|---|---|
| 9905..9995, as before (`tpmid=9950 tphalf=45`) | 162 | 61 | 2 | |
| 9915..10005 (`tpmid=9960 tphalf=45`) | 206 | 75 | 2 | 41 of 77 |
| 9915..9995 (`tpmid=9955 tphalf=40`) | 212 | 78 | 2 | 43 of 80 |

- Raising the early edge by 10 gives about a quarter more 13-kill endings; moving the late edge does nothing
  measurable. The runs share half their endings, so the difference is better established than two independent
  counts of 61 and 78 would be, but it is one set of 8 parts.
- Almost half the endings found with a new window were not found with the old one, so a full run with it is
  also a partly new population.
- Follow-up running: 9925..9995 and 9935..9995 on the same parts (`q_ab_e25.txt`, `q_ab_e35.txt`), then all 256
  parts with 9915..9995 (`q_m6_tp9955.txt`).

## 17. The main session's independent estimate of the 15-to-14 ratio (added 12:35)

From the 44 real 14-kill endings printed here, by shifting one or two Magikoopas' timers and balancing the rates
both ways (`lastlap.c balance` in the project root; AGENTS.md, "Last-lap analysis"): about 1 in 72, 95% range 1 in
40 to 1 in 200. It agrees with the 1 in 50 to 90 of section 7 and rests on hundreds of events instead of three,
though three endings carry 65% of it. So with about 105 endings and no 15, about 1.5 were expected (chance of none
about 23%; 8 to 59% over the range). Also from that work: a visible k = 0 pick hits 21 to 27% whatever the stream
alignment within reach, a k = 1 pick 16%, and on average 13.7 of 16 are visible and hittable at the event.

## 18. Outcome (added 13:00)

- `q_ab_e25.txt` (window 9925..9995, parts 8..15): 94 13-kill endings and 3 14-kill endings, against 61 and 2 with
  the old window and 78 and 2 with 9915..9995. 33 of its 97 endings were also found with 9915..9995, 17 with the
  old window.
- `q_ab_e35.txt` (window 9935..9995): stopped itself in its first part (part 8) on a `SOLUTION`: 4 endings with 13,
  1 with 14, 1 with 15.
- That 15 is candidate 2 of `../solutions.txt`. It scored 15 in every CPU model and the main session reports
  15/15 in the game (run `hand2`). The search is stopped.
- Cost: about 10.5 GPU-hours of search after the below-smin limit was loosened (two full populations, the stopped
  split runs and the window tests), roughly 17 with the earlier runs. The estimates made along the way were 4 to 7
  hours (range 1.5 to 30) and later 7 to 13.
- It was found with a timing window that no estimate here covered, in the first part tried, so its arrival says
  little about the rates in sections 7 to 17. The window tests do suggest those rates were held down by a
  window that began too early.
