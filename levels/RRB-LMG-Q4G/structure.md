# RRB-LMG-Q4G: the search for structure (2026-12-04)

The question: structural attacks or symmetries that could reverse the combination or greatly narrow the search
(after the guessing of plain codes was set aside, README "Where it stands"). This file is that search: what the
machine keeps, what it forgets, what a small change of the key does, and what follows. Everything here was run in
the game (smm2recomp, `build/smm2_rrb6`) or read from its logs; where a line is reasoning and not a measurement it
says so. Two more questions are probed in the two sections after that: working
backwards from the output, and a key only a tool-assisted run could enter. The section after those (2026-12-05) says
where the mixing is, what each usual attack would need, and closes four more ways round the key.

**In short.** The lock behaves as a one-way function of the key, and nothing found opens it.

| Question | Answer | How it is known |
|---|---|---|
| What exactly is the key? | For each star, the way it comes out under the pen: **424** ways for a star from the shaft (its 462 pen phases, of which 53 share 15 ways), a few more for the top row. About 10^55 keys with 37 stars (182 bits); the 60 drops ask for about 10^67 (222 bits). | `rl_A`, exact |
| Does the machine forget a disturbance of the seesaw? | Partly. A difference in the seesaw's **speed** shrinks and can vanish exactly (half of the 10^-6 pokes did). A difference in its **angle** never shrinks; only an exact return to level erases it. Any difference that changes one star's landing by one update is permanent. | `pk_A`, 126 runs |
| Is there a slow start, where a small key change shows only later? | **No.** Every smallest change of one star that reaches the arm at all alters the seesaw from that star's first landing (39 to 83 updates after the release), moves the first Goomba's arrival by a median of 3 updates, and is at chance level from drop 3. Of 83, none keeps the first three arrivals within one update. Moving one star late and another early is no gentler. | `mv_A`, 126 runs |
| Do different keys ever give the same run? | Only where a star's sideways place is wiped before it reaches the arm: against the side of the dotted-line block at the release (53 of the 462 phases come out in 15 shared ways), and in the pen for states off the shaft's family (the top row's). On the arm nothing of the kind was seen. | `rl_A`, `mv_A` |
| Does what a star keeps for the whole run (its sideways place) show in the output? | No: R2 0.0000 in 7,970 stretch times of 133 codes. | `key_imprint.py xphase` |
| Is there a hidden period in the stored times? | None beyond the lift's 426 and 213 (README). | scan with permutation null |
| Can a search go drop by drop? | No: it needs changes that keep the drops already passed and re-draw the next one. There are none (third row). | follows from `mv_A` |
| Can the output be worked backwards to states the key could be matched to? | **No.** A stretch time is read off the seesaw's angle while the Goomba crosses (the angle alone gives R2 0.88). Given the time to one update, the angle at the Goomba's entry is narrowed to 0.60 of its spread, and the seesaw 100 or more updates before the entry not at all (R2 0.01 at 300 updates). Further back the outcome sits in the stars' clocks: about 300 bits of state for 37 stars, of which a drop fixes 3.7. | `back_reach.py`, 21,014 crossings of 201 runs |
| Does a frame-exact (tool-assisted) input open a way? | **No.** It adds keys (about 10^112, of which some 10^48 clear), not control. After the release Mario has the one-update choice that is already counted and nothing else. Changes of two stars designed to cancel are as rough as single ones (none of 37 keeps three drops). Only a star still on its way can be added without touching earlier drops, and the last one arrives by about 13,050: drop 3. | `pr_A`, 102 runs; `cell_inputs.md` |
| Where does it mix? | In the rounding of each star's landing to a whole update: a flight lasts 42 + ceil((drop in height - 1.3125) / 4), and the sum of those roundings is all a star keeps of a run. One e-folding in 200 to 250 updates, 70 to 90 over the run. | `ms32`, 8,761 of 8,892 long flights; `pk_A` |
| Is there a way round the key that was missed? | Four more closed (2026-12-05): the refused Goomba at 12,325 is the area's cap of 100 loaded enemies, binding for two updates and never again; the random generator does not reach the machine; the icicle cannot be tripped from the star room; when Mario starts is no input. | `cap32`, `kick32`, `dly60`, `dly61`, old logs |

What is left is what was left before: his code, 182 bits that only he has. The details follow.

## Tools made for this

- **Poke entries** in a trial's warp list (`recomp/patches/lockhook.c`): `N:P:<profile>:<serial, 0 for all>:<hex
  offset>:<kind>:<value>` changes one field of live actors before update N: kind `f` adds to a float, `i` to an i32,
  `F` and `I` set them. `LOCK_TRIAL_FIELDS="prof:hexoff,..."` with `LOCK_TRIAL_FIELDS_OUT=<folder>` writes those
  fields after every update of a trial to `<folder>/<trial name>.fld` (`LOCK_TRIAL_FIELDS_FROM`); in tree mode the
  shared part is carried along. Built as `build/smm2_rrb6` (the shared `build/smm2` is untouched). An unpoked trial
  in this build gives the same line as before (`pk_test` against `tr_full_stand`).
- A poke "at N" changes the state that crossing events and field rows call update N; row N + 1 is the first after
  it. **Updates in this file are a trial's count**, one more than a plain run's log has for the same state, except
  where a plain run is named (`ms32`, `stars3`, `mem3`).
- `struct_cache.py` (a plain run's live log as arrays), `star_law.py` (the star's flight law and its landings),
  `struct_seesaw.py` (angle and speed per update from a memory dump or a `.fld` file), `star_pen.py` (the pen),
  `poke_trials.py` (trial files: `seesaw`, `moves`, `release`, `pairs`), `poke_read.py`, `move_read.py`,
  `release_read.py`, `pair_read.py` (their readers), `key_imprint.py` (does the key show in the stretch times),
  `back_reach.py` (how far back a stretch time reaches into the seesaw's history).
- Runs (`extracted/levels/RRB-LMG-Q4G/runs/`, trial files and tables in `extracted/levels/RRB-LMG-Q4G/struct/`):
  `pk_test`, `pk_A` (seesaw pokes), `mv_test`, `mv_dbg`, `mv_A` (star moves), `rl_A` (the release), `pr_A` (pair
  moves). The three codes
  used are from `t_full_stand.txt`: code 0 `N23.D5.LR.n` (20 stars in the pen), code 1 `N27.D5.LR-RL.n` (24),
  code 2 `D5.LR-RL.n1g1` (29).

## The star

Read from a star's memory over 1,753 updates (`mem3`) and checked on 13,594 flights of 32 stars (`ms32`,
`star_law.py`: **none off the law**):

- Sideways 1 px an update. At a wall it is put at the contact place (3399.9 or 3432.1 px in the pen, 3399.9 or
  3448.1 on the arm) and turns: 33 updates each way in the pen, 49 on the arm (a cycle of 98). Going right its x
  ends in .9, going left in .1.
- On the landing update the log shows fall speed 0 and the height of the surface. Then the speed is 3.8125 and drops
  by 0.1875 an update down to -4. Height k updates after a landing: 4k - 0.09375 k(k + 1) px for k up to 42, then
  4 px less each update. On a flat floor the bounce repeats every 42 updates. (On the landing update the arm carries
  the star, so the law is checked from the first update in flight.)
- Fields (offsets in the star's object): place +0x230/+0x234 with a copy at +0x310/+0x314, the place one update
  before at +0x304/+0x308, speed +0x23c/+0x240, a copy of the fall speed at +0x564 (+0x560 changes when the
  sideways speed does). Counters that run on (+0x404 age, +0x57c mod 16, +0xb44, +0xb6c) do not enter the motion:
  a star set onto another's place, height and fall speed stays with it for good (`mv_A`, `tw`: together at all 79
  snapshots to 27,900, three codes).
- On the arm (`ms32`, 12,300 to 30,000): flights of 22 to 64 updates, mean 41.91; 15.9% of landings are on the lift
  (its top is 79.95 px), 94 of 13,594 on the ground at y 2.0, the rest on the arm. A star's clock is a whole number
  (the update it lands on); against a fixed floor it falls behind by 0.21 to 0.29 update a bounce. Its sideways
  place in the cycle of 98 was kept exactly through the run. Two stars at the same place and height are one from
  then on (32 stars: 29 distinct states at 12,233 and 28 at 30,000, README).

## The key, exactly

- **In the pen** a shaft star enters in one state (x 3404.1 going left, y 254.6875, falling at 4) and repeats every
  462 updates (33 each way sideways, 42 a bounce). The plain model (`star_pen.py`) is exact for every shaft star
  through to the release (16 of 16 in `mv_dbg`, update by update from 12,066; 32 of 32 stars of `ms32` at 12,233).
  So a shaft star's pen state is its entry update mod 462.
- **The pen's right wall has a corner.** Column 215 is solid from row 14 up and open at row 13, above a cannon. A
  star that reaches the wall at the wrong height goes 0.8 px too far and is put back one update later: it has lost
  one update of its sideways cycle (*seen* update by update: `mv_dbg`, star 127 set 1 px to the right while going
  right, at 12,084 and 12,085). The shaft's family never meets the corner that way; states beside it do. Stars set
  1, 2 or 3 px to the right of a shaft phase's place come out as that same phase in 93, 97 and 91 of 148 cases (at
  3 px all 148 come out as some shaft phase); at 4 or 5 px only 4 of 148 do, and 85 and 95 come out in ways no
  shaft star does (`rl_A`, set at least 120 updates after the last entry, 400 or more before the release). So the
  README's "six families of 462 that time does not mix" was not right: time mixes them at this corner. **The top
  row's stars** enter off the family (twelve places, 15% of all entries in the full-length batches), and their pen
  state is not given by the plain model (star 129 of code 0 is 2 px from it at 12,066).
- **The release.** At 12,234 the two cannons are crushed. The dotted-line block at (212, 12) stays solid until
  about 12,250, so the floor goes in two steps, and a star that lands before its part goes takes one more hop of 42.
  Stars come out under the pen (y below 150 px) from 12,250 to 12,307, always falling at 4, at one of 21 sideways
  places.
- **Measured for all 462 phases** (`rl_A`: the 25 shaft stars of code 2 set to other phases by clock shifts, 1,000
  settings, each phase seen at least once and always coming out the same way): **424 different ways out.** 15 ways
  are shared by 53 phases: ten groups of four, three of three, two of two. They are the stars that come out first
  (12,250 to 12,264), and within a group the phases differ by multiples of 42: the same bounce, another sideways
  place. All of the groups of four come out at x 3407.1 going left. *Inferred from place and time, not read in the
  code:* these stars are held against the side of the dotted-line block while it is solid, which wipes their
  sideways place.
- So the key is a multiset of ways out. With n shaft stars: 10^46.8 (30), 10^50.3 (33), 10^54.7 (37), 10^58.0 (40).
  The 462-phase count used before was 10^56.1 for 37: the merging takes a factor 24. The top row adds states.

## The seesaw: what it keeps

(The law itself is in `seesaw.md`.) Two more facts, both read from traces:

- **The angle step is coarse.** The step is acos(1 - speed^2 / 128), formed in float32: 1 - speed^2 / 128 moves in
  steps of 2^-24, so at speed 0.02 there are about 52 values of the step and below a speed of about 0.002 the angle
  does not move at all. Two runs whose speeds differ by 10^-6 can have the same angle, update after update.
- **Exact returns to level** (angle and speed set to 0) are rare with many stars: after 12,400 code 0 has 18 spells
  (the first at 17,827), code 1 seven (17,831), code 2 two (18,555 and 27,014). At a clamp: never, but for 2
  updates in code 2. In `ms32` the acceleration is exactly +-0.0015 on 58.9% of updates, 0 on 9.4%, larger on 31.7%.

### The same code, with the seesaw disturbed (`pk_A`)

Three codes, each run unchanged and with one poke of the seesaw at one of eight updates (12,460 to 23,000): 126
full-length runs, none failed. "Leaves" means the angle comes to differ from the unchanged run by more than 1 degree.

| Poke | Runs | Bit for bit the same again | Leave | Updates until they leave: median (range) |
|---|---|---|---|---|
| speed -10^-6 | 24 | 12 | 12 | 851 (272 to 4,951) |
| speed +10^-6 | 24 | 12 | 12 | 1,359 (430 to 3,607) |
| speed +10^-4 | 24 | 3 | 21 | 255 (88 to 887) |
| speed +10^-2 | 24 | 1 | 23 | 15 (14 to 390) |
| angle +0.00017 degree | 9 | 1 | 8 | 1,433 (553 to 5,562) |
| angle +0.017 degree | 9 | 0 | 9 | 269 (90 to 1,744) |
| angle +1.68 degrees | 9 | 0 | 9 | 1 |

- A run that has left never comes back (30 to 50 degrees apart at the most, other Goomba times from then on).
- *Seen in two traces.* Code 0, speed +10^-6 at 12,650: the angle never differed at all; the speed difference
  shrank by 0.95 in each dead-zone update and by the factor -0.05 at each brake (8.6 x 10^-7 to -4.1 x 10^-8 at
  12,844, then to 1.6 x 10^-9 at 12,993) and was exactly 0 from 13,072. Code 0, angle +0.00017 degree at 16,100,
  the one angle poke that vanished: the difference stayed at exactly 0.000168 degree for 1,726 updates and was gone
  at that code's first exact return to level (17,827); a last trace in the speed (the riders' places) went at a
  brake at 18,106.
- So the seesaw's own two numbers are not where the chaos is. **Speed differences are contracted** (a brake about
  once a Goomba). **Angle differences are neutral**, erased only by an exact return to level. A run leaves when the
  difference makes one star land an update earlier or later; that is a whole-number change of a star's clock, and
  nothing takes it back.
- The same code after it has left is as far from itself as from another code, apart from what the star count
  explains: over these three codes 14 to 25% of the stretch variance goes with the code in every band of drops, and
  the spread within a code is 17.5 updates at drops 1 to 10 and 11 to 12 after (`key_imprint.py anova`; ten values
  more than 60 from their drop's median left out: a Goomba held on the arm or a wrongly matched target, one of
  them 1,734).

## The smallest changes of the key (`mv_A`)

A star's state is set, while it is in the pen and in flight, to the state of a neighbouring phase: its clock one
update late or early (`c+1`, `c-1`), or its place 1 or 6 px to the right or left at the same height (`x+1`, `x-1`,
`x+6`, `x-6`; 6 px is the step between shaft phases of one bounce). Six stars in each of three codes, plus three
pairs a code with one star late and another early (`bal`). A star set to its own state changes nothing (three of
three), so the count is right. 126 full-length runs, none failed.

- **15 of the 108 single moves are no change at all:** the star is back on the unchanged run's state before it
  reaches the arm, and the run is the same bit for bit through all 60 drops. 11 of 18 for `x+1` (the pen's corner
  takes the extra pixel away), 2 of 18 for `x-1`, 1 each for `x+6` and `x-6` (one of them, star 189 of code 2, falls
  out of the pen 4 px away and turned round, and is the unchanged run's star again by 12,300).
- **Every other one changes the machine at once.** The seesaw first differs 39 to 83 updates after the release (the
  star's first landing). The angle is more than 1 degree off after a median of 371 updates (164 to 937, half of
  them between 280 and 431); by 1,000 updates after the release every one is.
- **The drops, for the 83 moves that are a change** (and that did not move the star's fall by a whole hop):

  | Drop | 1 | 2 | 3 | 4 | 5 | 6 | 10 | 20 | 30 | 60 |
  |---|---|---|---|---|---|---|---|---|---|---|
  | Median change of the Goomba's arrival, updates | 3 | 5 | 7 | 39 | 7 | 17 | 15 | 7 | 7 | 5 |
  | Arrival within 1 update of the unchanged run | 31% | 22% | 11% | 19% | 10% | 8% | 16% | 16% | 6% | 19% |

  Over drops 10 to 60 the arrival is within 1 update in 13.7% of cases: that is chance. Drop 3 is there already.
  26 of the 83 keep drop 1 within one update, 7 keep drops 1 and 2, **none keeps the first three.**
- **Pairs** (one star late, another early, so that the mean push is the same): 9 of 9 leave, after 165 to 546
  updates; 2 keep drop 1, 1 keeps two, none three. No gentler than one star.
- A move of 1 update or 1 px can also put the star's last landing on the other side of the floor's going: then it
  comes out a whole hop (41 to 43 updates) later or earlier (10 of 108, not counted among the 83). That is a large
  change from a small one.

So there is no slow start. The smallest thing that can be changed in a key re-draws the first drop two times in
three and everything from the third drop on.

## Does the key leave a trace in the output

- **The sideways place** is the one thing a star keeps for the whole run. Over 133 codes run through all 60 drops
  (7,970 stretch times, 20 to 39 stars; each drop's mean and star-count slope removed, residual spread 17.99) the
  stars' places in the cycle of 98, taken exactly from their entry states, explain nothing: first harmonic R2 0.0000
  (0.004 update a star; shuffled codes give 0.0001 at the 95% level), second 0.0000, third 0.0004 (below its null's
  0.0008), the whole 98-bin kernel by ridge has a negative cross-validated R2 (`key_imprint.py xphase`).
- **The stored times** have no period beyond the lift's: 426 and 213 explain R2 0.569 (residual spread 10.23); the
  best other period explains 0.174 of the rest, under the median of the scan's own maximum on shuffled data (0.179);
  the cycle of 98: 0.031, 49: 0.030, the bounce: 0.066, the Goombas' 149.5: 0.012.
- The star count shows in every band of drops (above); that was known and is what `full_fit.py` reads.

## What it means (reasoning)

- **A hash.** Everything the key holds enters within about 100 updates of the release, most of it is mixed by the
  first drop and all of it by the third, and 57 more drops follow. The state that carries the mixing is the stars'
  whole-number clocks, coupled through an angle that keeps every offset; each star is simple, the coupling is not.
- **Counting.** A drop kills by chance once in 12 to 15, so 60 drops pass one key in 10^65 to 10^71. With 37 stars
  there are 10^55 keys: among keys a person can enter (spring-timed, at most about 40 stars) the maker's is almost
  surely the only one that clears. A clear by hand means his key.
- **Finding it from the stored times** would need a way to test part of a key. There is none: no part acts late
  (above; and nothing of Mario's reaches the machine after the release, README), the stars' effects do not add past
  the first drop, and keys that differ never meet again on the arm. The stored times fix the key only through a full
  run of each candidate: 10^55 of them.
- **Frame-exact keys** (jumps timed to the update, up to 104 stars: about 10^113 to 10^117 keys) do hold many
  solutions. Finding one drop by drop needs changes that leave the passed drops alone and re-draw the next; `mv_A`
  says a change re-draws all drops from the third, so each further drop costs a factor 12 to 15 over all the ones
  before it. That is the full 10^65, with any simulator. And such a key could not be entered by hand. (Probed
  further the same evening: "A tool-assisted key" below.)
- **The merging found** (424 ways for 462 phases; the top row's corner) is a real symmetry of the lock and the only
  one found. It takes a factor of about 24 off 10^56.

## Working backwards from the output (2026-12-04, late evening)

The owner's question: can one compute backwards from the output that is needed to the states before it that would
give it? The README has the first answer ("Working the check backwards", 2026-12-02 and 03): the check goes back for
free from "60 kills" to "the target Goomba takes T_i updates over the stretch", and stops at the arm. Measured
again here with 25 times the data, and taken one step further back. Nothing new was run:
`.venv/bin/python -I levels/RRB-LMG-Q4G/back_reach.py` reads `pk_A` and `mv_A` (the seesaw's angle and speed on
every update, every Goomba's crossing of x 219 and x 225). A changed run is its base again until the change shows,
so a run counts from 600 updates after its angle first differs from its base's by 1 degree: **21,014 crossings of
201 runs** (stretch mean 179.5, spread 15.3).

- **A stretch time is read off the angle while the Goomba crosses.** The angle sampled every 4 updates from the
  entry to 240 after it gives the stretch with R2 0.876 on runs left out (a plain ridge fit; the Goomba's number in
  the schedule alone gives 0.380). Any quarter of the crossing gives 0.54 to 0.68, the 60 updates before the entry
  0.64, the 60 before those 0.42, and 120 to 240 before the entry 0.20.
- **The seesaw's two numbers at one update say little, and soon nothing.** R2 of the stretch on (angle, speed) at
  one update, from a table of 24 x 24 quantile cells; the third column is of what the schedule leaves, the fourth
  that share as bits (a drop asks for 3.7):

  | Updates before the entry | R2 | R2 of what the schedule leaves | Bits |
  |---|---|---|---|
  | 0 (the entry) | 0.74 | 0.52 | 0.53 |
  | 40 | 0.62 | 0.42 | 0.39 |
  | 80 | 0.22 | 0.20 | 0.16 |
  | 120 | 0.10 | 0.09 | 0.06 |
  | 200 | 0.05 | 0.06 | 0.04 |
  | 300 | 0.13 | 0.014 | 0.01 |
  | 600 | 0.05 | 0.004 | 0.00 |
  | 1,000 | 0.04 | 0.000 | 0.00 |

  (The plain R2 keeps a few per cent at every distance because the seesaw and the stretch both follow the lift's
  and the Goombas' fixed timetable; that part is known without the output.)
- **The other way round, which is the backward step itself.** Among crossings that took the same time to one
  update, the angle at the entry has 0.60 of the spread it has over all crossings and the speed 0.98; 100 updates
  before the entry the angle has 0.97, at 200 the same, at 600 0.99. So a required time marks a wide band of
  seesaw states at the Goomba's entry and no band at all one Goomba interval (149.5) earlier.
- **The 60 conditions are separate.** What the schedule leaves of one crossing's time goes with the next Goomba's
  by -0.15 and with the next target's (two Goombas on) by -0.14; three on +0.08, four and more under 0.03.

**What it means** (reasoning from these numbers and the ones above).

- Going back from a kill, the first step is exact (the README's table), the second gives a band of angles at the
  entry, and there the seesaw stops carrying it. It has to: the seesaw is two numbers that everything on it rewrites
  every update, and 100 updates before the entry about 130 star landings are still to come before the Goomba is
  across (one every two updates in these codes). What decides the crossing that far back is where every star is in
  its two cycles.
- **So the state that separates past from future is all of the stars.** On the arm a star is a place in its
  sideways cycle of 98 and a count of updates since its last landing (about 43 values): 12 bits, about 300 for 37
  stars taken as a set. A drop fixes 3.7 of them and says nothing of which. A legal start is 182 of those 300 (424
  ways out for each star).
- **Backwards is the same test over a larger set.** Forwards one walks the 2^182 legal starts and tests the drops.
  Backwards one would walk the states that satisfy the last drop, 2^296 of them, and could test "every star was in
  the pen at 12,233" only at the far end, since the machine is close to one to one on the arm (stars merge rarely;
  the seesaw loses a little at its clamp and at an exact return to level) and so thins nothing on the way. A
  reverse tree is thin when what is required is a whole state; here it is 3.7 bits of one, sixty times.
- **Meeting in the middle** needs a small middle or two parts of the key that act apart. The middle is all of the
  stars (this section), no part of the key acts late (`mv_A`), and their effects do not add (`star_effects.md`).
- What working backwards did give is in use: the 60 required times, and from them the slow things of his run (the
  star count, the blaster, the Dry Bones' place; README, "All trials read together").

## A tool-assisted key (2026-12-04, late evening)

The owner's second question: is there more hope in a solution only a tool-assisted run could enter? Three parts:
what frame-exact input adds before the release, what it adds after it, and whether a finer key can be searched
more cleverly than by drawing. One new batch, `pr_A` (102 full-length trials, 1,100 s on three jobs).

**Before the release it adds keys.** A jump releases a star on a chosen update (README, "A jump does it too"), so
any of the 424 ways out can be had for any star, with up to 104 stars: 10^112 sets of them (10^55 with 37). More
still with the top row's own entry places, the roof blaster on or off, and stars still on their way at the release.
At one clear in 10^65, some 10^48 of those keys clear. **A tool-assisted clear exists; the question is only how to
find one.**

**After the release it adds nothing** (the record read for this; *seen* in the runs of `cell_inputs.md` and
`star_power.md`). The level is SMB1 style: no wall jump, spin or ground pound.

- Mario's one late input is the drop's timing: on time or one update late, drop by drop (LEFT against the blaster;
  at drop 1 a jump also gives two late). That is the three-update window already in "once in 12".
- Every other input in the cell (RIGHT, DOWN, the two alternating, LEFT after the hit, the same while invincible)
  leaves the icicle, every Goomba and the Dry Bones bit for bit as without it, to the end of the run. He has 0.012
  tile between the two blasters, a one-way ceiling at y 3, and from 12,895 a Muncher over him.
- Before the cell: a landing 23 updates late (possible only while invincible) fires one more Goomba early, and the
  roof blaster knocked off does the same at 12,325. Both act once, at the start: more keys, no control.
- **What would break the lock is the cell, not the key** (reasoning from the measured trigger). The icicle leaves
  26 updates after Mario's x first goes below 234.5, and kills what is under it 14 or 15 updates later. A target
  Goomba's arrival is known 95 updates ahead (it leaves the stretch, then takes 53 and 42). If Mario could cross
  that line when he chose, every drop could be timed to its Goomba, with any stars or none. He crosses it only
  when the conveyor carries him, at the hit + 16 or + 17. Nothing tried moves him otherwise, and nothing here
  looked for a glitch that would.

**Stars still on their way are the one part of a key that acts late, and they end at drop 3.** A star that has
not reached the pen at 12,233 comes down the shaft onto the arm when it gets there (README, "Late stars": seen
from 12,256 to 12,880 in 882 codes). Until then it changes nothing, so it can be chosen after the drops before it
are settled. *Inferred* for the latest one: a jump in row 15 at about 12,180 (he still has to reach the waiting
spot) and the longest journey, 874, make 13,050. Target 1 (the second Goomba, fired at 12,515) is on the stretch
about 12,540 to 12,720, target 2 12,810 to 12,970, target 3 13,085 to 13,280. So drops 1, 2 and 3 could be settled
one after the other (the third from the arrivals between about 12,970 and 13,050 only), three times 12 trials for
12 x 12 x 12. After 13,050 every star is on the arm.

**Changes designed to cancel are as rough as any** (`pr_A`; `poke_trials.py pairs`, `pair_read.py`; table in
`struct/pr_A_read.txt`). The hope: with frame-exact stars one can make changes much smaller in effect than one
star's move, keep the drops already passed and re-draw the next. The gentlest such change: two stars on the same
path one update apart (clocks e and e + 1), moved apart by one update each (e - 1 and e + 2). The pushes they give
the arm are then the same in number, in sum and in mean time; only their spread changes. Sixteen pairs in the
three codes of `mv_A`, each run from its own base (B set onto A's path), with the two single moves as controls,
a wider spread (e - 2, e + 3) and twins moved one ahead and one behind. Updates after the release until the
seesaw's angle is 1 degree off its base, and how many moves keep the target's arrival within one update for the
first one, two and three drops (pairs where a star's fall out of the pen moved by a whole hop are left out: 4, 4, 3
and 4 in all):

| Change | Moves | 1 degree off: median (range) | Keep drop 1 | Drops 1 and 2 | Drops 1 to 3 |
|---|---|---|---|---|---|
| spread: e, e + 1 to e - 1, e + 2 | 12 | 340 (234..429) | 6 | 2 | 0 |
| wide: to e - 2, e + 3 | 12 | 291 (144..520) | 5 | 2 | 0 |
| twins: e, e to e - 1, e + 1 | 13 | 310 (147..441) | 4 | 1 | 0 |
| one star one update (the controls) | 44 | 273 to 388 by kind (148..1,039) | 16 | 6 | 1 |
| one star, any smallest move (`mv_A`) | 83 | 371 (164..937) | 26 | 7 | 0 |

- The seesaw first differs 54 to 91 updates after the release, at the moved star's first landing, in 93 of the 96
  comparisons (227 to 257 in the other three). None returns to its base. The pairs are neither slower nor kinder
  than the single moves they are made of.
- Why (reasoning; `seesaw.md`): a landing's push is not a fixed amount. It is set by thresholds on the torque sum
  at that update, which the Goombas and the Dry Bones change every update, so two pushes moved in opposite ways do
  not cancel; and the arm keeps every angle offset.
- **By determinism there cannot be a silent change.** Two runs in the same state stay the same; a change that
  shows only at drop k has to sit somewhere the machine does not read until then. The only such place is a star
  not yet on the arm (above).
- **A and B exchanged is the same run, to the last bit but one** (3 pairs). All 60 drops and the angle on every
  update are equal. In two of the three the seesaw's speed differs by up to 7 x 10^-9 for spells of 1 to 126
  updates, five and nine times in the run, and returns each time: *inferred*, the riders' torques are summed in
  the order of their serials. So a set of ways out fixes the run, as far as seen; that the order of release could
  matter through such a spell is not excluded.

**How far a search over frame-exact keys gets** (reasoning from the table). To pass drop d + 1 from a key that
passes d, a change must keep d arrivals and move the next into its window (1 in 12). Smallest changes keep one
drop 33 times in 100, two 10 times, three under 1 time (127 single moves: 42, 13, 1), and from there a changed run
is another run: each further drop is kept by chance, about 1 in 7 (`mv_A`, drops 10 to 60). A key has a few
hundred smallest changes and some 10^5 pairs of them. That settles three drops, perhaps four or five with pairs,
which the late stars do as well; beyond, each drop costs its factor of 7 to 12 whether one climbs or draws.
**57 drops at 1 in 9.5 to 1 in 12 are 10^56 to 10^62 full runs**, on any simulator, and the key found could not be
played by hand. Among frame-exact keys the maker's is not special, so there is no cheaper target than a clear.

## Where the mixing is, and what each usual attack would need (2026-12-05)

Can a video game lock really implement something unbreakable? This section is what can be said to that: what in the machine does the mixing (measured on logs
already there), what each standard way of breaking a mixing function would need from this one, and four more ways
round the key that were tested and are closed. Reasoning where it says so.

**A star is a clock that rounds** (`ms32`, 13,594 flights; the law is the one above).

- A flight of 42 updates or more lasts 42 + ceil((H0 - H1 - 1.3125) / 4), H0 the height it left from and H1 the
  height it lands at, in px: **8,761 of the 8,892 such flights** (the other 131 are an update off, not looked into:
  the arm moves under the star on the landing update). The 4,702 shorter flights land on the rising arm before the
  fall speed has reached 4.
- So the number c = update + height / 4 grows by 41.67 + r a bounce, where r, between 0 and 1, is what the ceiling
  adds: mean 0.473, spread 0.273, close to even. Without the rounding a star would remember nothing: its landings
  would be a fixed row 41.67 updates apart read through a quarter of the arm's height at that moment, the same in
  every run. **All a star keeps of a run is the sum of its roundings**, a slow walk of about 0.27 update times the
  square root of the bounces (some 6 updates over the 420 bounces of the output phase), and that sum is where two
  runs part for good. (Long falls alone. Measured with the short flights in, the ladder moves 0.78 update a bounce
  and 9 over 400 bounces: "A star as a function".)
- A landing moves by one update when the height it lands at crosses a step of 4 px, which at a lever of 3 to 6 tiles
  is a step of 2.4 to 4.8 degrees of the arm. 7.7% of flights end within 0.2 px of a step. *Reasoning, and a check
  of it:* an angle difference of 0.017 degree is 0.02 px at the stars, so it moves about one landing in 190; with 32
  stars that is one in about 250 updates, and the pokes of that size left after a median of 269 (`pk_A`). The pokes
  of 0.00017 degree left after a median of 1,433 where the stars' steps alone would take some 25,000: so the
  seesaw's own thresholds (the dead zone at a torque of 15, the brake, the blocked test) take part in the growth.
- The growth by that table is one e-folding in 200 to 250 updates: 70 to 90 over the output phase, 1.3 a drop.

**What each attack would need** (reasoning from the measurements of this file).

| Way in | What it needs | What the machine gives |
|---|---|---|
| Try the keys | few enough keys | 10^55 a person can enter; the game tests 10^5 a day, a simulator 2 * 10^8 to perhaps 10^10 ("The lock in bits", below) |
| Meet in the middle | two parts of the key that act apart, or a small state between two halves of the run | every star acts from its first landing; between any two drops the state is every star's clock |
| A difference that stays silent (climbing drop by drop) | a change the machine does not read until later | every star is read every 42 updates; the only unread ones are still on their way, and the last is on the arm by drop 3 |
| Steering (refine the start until each drop falls right) | a dial finer than the mixing: something continuous, or input while it runs | the key's smallest step is one update of one star, at full size within three drops; nothing of Mario's reaches the machine after the release |
| Backwards from the output | a required state that is small | 3.7 bits of about 300, sixty times |
| Solve for the arm (given the arm's angle through time every star is a separate, trivial clock) | the angle's whole history | sixty numbers that each read about 100 updates of it |
| A tame class of keys | a class whose output can be aimed | a tame machine gives a regular output; the stored times are a chaotic run's, sixty unrelated numbers |
| Round the function | a second way to kill, to trip the icicle, or to act on the machine late | below, and README "Attack strategy" |

**Why a game can do this at all** (reasoning). Being hard to invert is cheap: any map that mixes a little becomes
one-way when it is run long enough. A cipher is hard to design because it must do that in a few fast rounds and
stand study. This machine spends 300 seconds on one key and mixes for 17,700 updates, so crude parts are enough.
What makes it a lock and not only chaos is three choices of the maker's: the whole key is loaded before the machine
starts (the pen), the player is shut out once it runs (the cell), and the output asked for (222 bits) is larger than
a key a hand can enter (182), so there is no second key to find. The lock that fell here (N7Q-04Y-GSF) took input
while its machine ran; 3V8-C74-BMF's key is 38 bits, which a simulator enumerates.

**Four more ways round, tested** (2026-12-05; `build/smm2_rrb7`, the hooks `LOCK_CAP_OUT` and `LOCK_RNG_KICK`).

- **The refused Goomba is the area's cap on loaded enemies, and nothing more can be had from it.** The game counts
  an area's live actors by category, and a spawner is refused while the category of what it makes is at its cap
  (*read*: the check is main+0xd88890, its one exit main+0xd88a7c with w0 = 1 for "refused"; caps at main+0x23c986c:
  1 for category 4, 100 for 5, 6, 7 and 9, 50 for 8, coins). *Seen* (`cap32`, the 32-star pad, the roof blaster
  standing): the sub-area holds exactly 100 of category 5 (enemies and objects; the stars are category 6) through
  the whole input phase, 99 at 12,288 as a crushed cannon's remains go, 100 at 12,301 with the first Goomba, the
  try of blaster 98 at 12,325 refused at 100, and 99 at 12,327 as the second cannon's remains go: **two updates
  decide it.** After that it never reaches 100 again (99 at the most, for the last time at 12,825; 96 by 13,300 and
  39 at 29,920, as the corridor's springs leave one by one), and of the 246 tries after 12,000 two are refused, this
  one and the tall blaster's last at 12,086. The
  tall blaster (serial 104) tries every 190 updates through the input phase and is refused by the cap every time;
  with the roof blaster dead and the count at 99 it still makes nothing (`wp_tw_kill`: no actor is born from it), so
  the time of the knock-off stays no input. From the cell Mario can add no actor of that category.
- **The random generator does not reach the machine.** One extra draw of the area's gameplay generator before
  update 1,900 (`kick32` against `cap32`) makes every later draw another number, and every logged field of every
  live actor is the same on every update from 12,200 to 14,976.
- **The icicle cannot be tripped from the star room.** In `cell1` Mario walks gap row 15 through its two-tile range
  (x 230.5 at 2,322 to 234.5 at 2,364) and steps down to the waiting spot; the icicle is live and in place the
  whole time and never moves (the same in `wait1`, `f218`, `sc_S1`, 1,800 to 12,300). It needs him below it, and
  below it only the cell reaches its range.
- **When he starts is no input.** The three-star pad with its start delayed by 60 and by 61 updates (`dly60`,
  `dly61` against `stars3`): every live actor's place and speed and Mario's place are the reference's, shifted by
  exactly 60 and 61, on all 12,001 updates from 1,900 to 13,900. The sub-area has no clock but its own, which
  starts when he comes out of the pipe.

## The lock in bits, and what brute force would cost (2026-12-05)

The owner's question. Counting only, no new run; the simulator's rate is an estimate, since none is written.

| What | Count | Bits | From |
|---|---|---|---|
| **His key** among the keys a person can enter: a multiset of ways out of the pen, 424 for a star | 10^46.8 (30 stars), 10^54.7 (37), 10^58.0 (40; 32 to 40 taken together the same) | 156, **182**, 193 | the ways out are measured (`rl_A`); the number of stars is read off the stored times (32 to 40, most likely 37 or more) |
| **The check**: 60 drops, each passed by chance once in 12 (LEFT used well) to once in 15 | 10^65 to 10^71 | 215 to 234 (222 at 3.7 a drop) | kills counted in the logs |
| Any clear with a frame-exact key ("A tool-assisted key") | 10^56 to 10^62 trials | 186 to 206 | reasoning from `mv_A` |
| The video's own estimates | 100!/50! in, 20^60 out | 311 in, 259 out | the video |
| Narrow families, if his code were in one: five or six rows of the seven spring columns, each row whole in a drawn order; those six rows in any order; 42 such blocks in one drawn order | 10^18.5, 10^22.2; 10^25.1; 10^51.1 | 62, 74; 83; 170 | counting; nothing says his is among them |

**The effective depth is the key's: about 182 bits** (156 to 193 for 30 to 40 stars). The check is wider than the
key, so the chance that any other hand-enterable key clears is 10^-7 to 10^-16 and the work is finding his: half the
keys on average, 10^54.4 trials with 37 stars. Nothing found shortens that (no part of a key can be tested alone),
and a frame-exact search for any clear costs as much or more.

**A simulator's rate.** Measured on the PC's card (RTX 3080 Ti) for the one exact port there is: the chamber
simulator of 3V8-C74-BMF does about 1,000 to 1,900 trials a second, a trial being 2,733 updates of 11 moving actors
(more with items out), so 3 to 6 * 10^7 actor-updates a second. Here a trial to the first drop is 537 updates
(12,233 to 12,770) of about 44 actors (37 stars, the seesaw, the Goombas on their way, the Dry Bones, the icicle):
24,000 actor-updates, and the trials that pass a drop and go on add 4%. **About 2,000 keys a second, 2 * 10^8 a
day**, for a port of that kind. An event-driven model (a star touched only at its landings) might reach 10^5 a
second, 10^10 a day: that is the "perhaps 10^10" written before, the hopeful end and not a measurement.

| Space | Keys | GPU-hours at 10^5 keys a second | at 2,000 a second |
|---|---|---|---|
| Five rows, each in a drawn order | 10^18.5 | 10^9.7 | 10^11.4 |
| Six rows, each in a drawn order | 10^22.2 | 10^13.4 | 10^15.1 |
| Six rows in any order | 10^25.1 | 10^16.2 | 10^17.9 |
| All keys of 30 stars | 10^46.8 | 10^38.0 | 10^39.7 |
| **All keys of 37 stars** | 10^54.7 | **10^45.9** | **10^47.6** |
| All keys of 40 stars | 10^58.0 | 10^49.1 | 10^50.8 |
| Any frame-exact clear | 10^56 to 10^62 trials | 10^47.4 to 10^53.4 | 10^49.1 to 10^55.1 |

(Half the space, the average; the last row is trials, not halved.) For scale: one card for a year tries 6 * 10^10
to 3 * 10^12 keys, a space of 37 to 42 bits; the universe is 1.2 * 10^14 hours old; 3V8-C74-BMF is about 30 bits
(one input in 10^9 wins).

## A star as a function (2026-12-05)

The owner's question: has a simpler function been tried that predicts where each star ends up, in place of the
physics? For a star alone, yes, at each of its three stages; `star_rule.py` adds the two counts of this section
(`ms32`, 32 stars, 12,320 to 30,000, 13,472 flights).

- **Block to pen**: a table and a bump rule (`warp_codes.md`). **Pen to the way out**: the entry update mod 462,
  then one of 424 ways out, measured for every phase (`rl_A`, "The key, exactly"). Up to there a star has an end
  state, and it is what the key is counted in.
- **On the arm a star has no end state.** It bounces until the run is over, about 420 times, and every launch is the
  same (3.8125 px an update whatever it fell at), so it carries nothing of its own but the update it last landed on
  and its place in the sideways cycle of 98.
- **With the arm's angle given, one line tells every landing.** The star lands on the first update on which it is
  falling, was above the arm the update before, and its free height (the flight law, from its launch) is at or under
  the arm's top under it, 56 + (x - 3496) * tan(angle) + 8 / cos(angle) px, with that update's angle and its x on
  that update. The top fits the logged landing heights to 0.0002 px (the largest miss of 11,169 is 0.0011). The rule
  gives the landing update of **13,462 of the 13,472 flights (99.93%)**: all but 7 of the 11,169 that end on the
  arm, and it catches none too early of the 2,303 that end on the lift, the ground or a ledge by a wall, but 3. The
  ten: two ties (the star is 0.0001 and 0.0004 px under the top one update before the game lands it, inside the
  formula's own error), five on the update a star turns at a wall (landed while 0.03 to 0.56 px above the top at its
  middle), and three stars the arm went past as it swung up at 17,570 (they came down on the ground under it). The
  collision code behind those is not read. (The rule of "Where the mixing is", 42 + ceil((H0 - H1 - 1.3125) / 4),
  is this one for a long fall onto an arm that stands still for that update; its 131 misses were the arm moving.)
- **With nothing given, a star is a poor clock.** Against a fixed period (the mean flight, 41.91 updates) its
  landing update is off by 3.7 updates (sd) one bounce on, 6.3 at 14 bounces (the first drop), 7.0 at 100 and 10.5
  at 400, with misses up to 39: a quarter of its cycle of 42. The ladder (update + height / 4), which takes the
  arm's height out, is off by 0.78 after one bounce, 2.6 after 14, 5.3 after 100 and 9.1 after 400. (That replaces
  the "0.27 times the square root of the bounces" above, which counted only the roundings of long falls: the 35% of
  flights that end on the rising arm before the fall speed reaches 4 move the ladder more.)
- **What the output needs is every landing to the update.** A run parts from itself when one star lands an update
  early or late (`pk_A`), and one star moved by one update re-draws the first drop two times in three and every drop
  from the third (`mv_A`). So the function has to be the exact one, and its missing input is the angle at each
  landing, to about 0.02 px at the star (0.017 degree moves one landing in 190). The angle is made by all the stars'
  landings through the seesaw's thresholds: each star is simple, the loop through the arm is the machine.
- **What a predictor that is only roughly right is worth** (reasoning). One that leaves a share 1 - R2 of a drop's
  spread gives half of log2(1 / (1 - R2)) bits a drop. The best found, the star count and the slow load (14 to 25%
  of the stretch variance, `key_imprint.py anova`), is 0.11 to 0.21 bit a drop, 7 to 12 bits over the 60 drops of a
  key of 182: it is what `full_fit.py` read (32 to 40 stars). To give the key a predictor must be right to the
  update, 2 or 3 updates of a spread of 11 to 17.5: R2 over 0.99.
- **The closed loop** (the star's rule with the seesaw's law, which is bit for bit already, `seesaw.md`) is the
  simulator of the section above: faster trials, the same number of keys. Unread for it: the blocked ray, how the
  arm carries what walks on it, the lift, and the collision code behind the ten flights.

## Not done

- The collision code behind the pen's corner and the block's side was not read; the release map is measured, its
  cause inferred.
- The top row's stars: where each of their twelve entry places ends up at the release was not mapped (the scan of
  states 1 to 5 px off the family says most of 1 to 3 px fall onto the family).
- The Goomba's law on the arm was not fitted (one track printed: fired at 1.48 px an update, bounces on the note
  block at the pivot, walks at 0.5 from about 30 updates on; on the arm it gains about 0.486 px an update).
- No simulator was written; nothing here needs one.
- No search for a glitch that moves Mario in his cell (or out of it); the cell was probed with ordinary inputs
  only (`cell_inputs.md`, `star_power.md`). Not tried there: a jump together with LEFT at drop 1, and an invincible
  Mario at a conveyor shift. *Reasoning since (2026-12-05), from the measured numbers:* at the top of a shift
  the two blasters leave him 234.494 to 234.506 and the icicle's line is 234.5, the middle of that play, so
  whatever he does in the cell he can cross it only within an update or two of the hit + 16.
- The collision code behind the ten flights of 13,472 that the landing rule of "A star as a function" misses (two
  ties, five at a wall turn, three stars the rising arm went past). The 131 misses of the flight-length rule were
  the arm moving under the star, which that rule takes in.
