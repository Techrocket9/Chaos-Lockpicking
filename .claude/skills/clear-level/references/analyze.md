# Stage 1: find out what the lock is, and whether it can be opened

The result is five facts and a verdict. Expect hours, not days. Write each fact into the level's README as you get it.

1. **Route:** how Mario gets from the start to the lock, and from the lock to the goal.
2. **Input:** what the player really chooses (which blocks, duck or not on each bounce, when to hit a switch).
3. **State:** what that choice changes, up to the moment that decides.
4. **Check:** what has to be true, and when, for the course to be cleared.
5. **Odds:** how often a random input passes, and what the search would cost.

Good models to read first: `levels/LGN-544-TLF/README.md`, a compact first pass (its odds are still a rough figure from
three events, not the count asked for below); "The lock" in the 3V8-C74-BMF record; "How hard is it" in RRB-LMG-Q4G's.

## Look at it

Run everything from the repo root. `<bin>` is `levels/<ID>/course/course_data.decrypted.bin`.

```bash
python3 -I tools/course_map.py <bin> main        # a text map; also sub, and "main x0 x1 y0 y1" for a part
python3 -I tools/parse_course.py <bin> sub       # every object with its settings, its name, and what it holds
```

Read the list under the map: it names every object without a letter, and the tiles that hold two objects. In
2DF-VK8-82H (an easy lock this guide was tried on; it has no folder here) that list was the lock's whole idea (an
enemy or item hidden in each of 100 bricks), and the map alone does not show it.

The level viewer at `https://smm2.wizul.us/smm2/level/<ID without dashes>` draws both areas, including what the
?-blocks hold (give it half a minute to load). Also look at the maker's description, which often gives the idea away,
and what `new_level.py` printed from the community's list. A guessed difficulty of "easy" there usually means few
moving things and few inputs. The list also notes some earlier uploads of the same lock (`AGENTS.md`, "Fetching a
course").

## Run it

A pad file has one line per stretch of updates (60 a second): `30 -` waits, `33 RIGHT` holds right, `15 RIGHT A` jumps.

```bash
printf '600 -\n' > levels/<ID>/idle.pad
TITLE_MOD=$PWD/extracted/levels/<ID>/title_mod LOCK_HIDE_TITLE=1 LOCK_LIVE_OUT=$PWD/extracted/levels/<ID>/runs/idle/live.bin \
  sh recomp/run_course.sh extracted/levels/<ID>/runs/idle levels/<ID>/idle.pad 100,300,590
.venv/bin/python -I tools/read_trace.py extracted/levels/<ID>/runs/idle/trace.bin 60    # where Mario was
.venv/bin/python -I tools/read_live.py extracted/levels/<ID>/runs/idle/live.bin         # everything else that moved
```

Look at the `recomp_frame_<n>.png` screenshots yourself. A blank SMB1 course means the game did not accept the course
file. If no `trace.bin` has appeared after a minute, the game hung at its start: stop it and run the same command again.

Then build the route a few steps at a time into `levels/<ID>/route.pad`. `tools/try_input.py` is the short way to run a
pad: it handles the hang, and prints Mario's place at the end, every death with a name, and the counter if you gave it.

```bash
.venv/bin/python -I tools/try_input.py <ID> r1 levels/<ID>/route.pad --shots 200,400
```

How Mario moves, to save you a few runs: from standing he reaches full walking speed (1.5 px an update, 16 px a tile)
after about 40 updates, 40 px on. After letting go he slides up to 22 px; 8 updates of the opposite direction stop him.
DOWN on a pipe works within about 4 px of its middle. (Seen in SMB1 style; NSMBU starts the same way. Water differs.)

The measuring options are described in `AGENTS.md` ("Running a course in smm2recomp") and in the comments of
`recomp/patches/lockhook.c`. The ones that answer stage 1's questions:

| Question | Option |
|---|---|
| What moves, and where? | `LOCK_LIVE_OUT` |
| What dies, and when? | `LOCK_DIE_OUT` (no file at the end: nothing died) |
| Where is the clear counter? | `LOCK_SCAN`, then `LOCK_COUNT_ADDR` |
| Who uses the game's dice? | `LOCK_RNG_OUT` with `tools/read_rng.py` |
| Does the outcome depend on the dice? | `LOCK_RNG_KICK`, which advances them once: is anything different? |
| Can I test the room without the walk there? | `LOCK_WARP` or `LOCK_WARPS` over short distances; `tools/patch_course.py` on a copy |

## Work out input, state and check by changing one thing

Two runs that differ in one thing are worth more than ten different runs. Compare their logs update by update.

- **Input.** Change one block, one duck, one jump. Then make the same choice later or earlier. If the logs are
  identical, timing does not matter and the input is smaller than it looked (3V8-C74-BMF: only *which* blocks).
- **Check.** Watch a whole run to the deciding moment. Which things must be where, on which update? Work out the exact
  rule from cases just inside and just outside it. The kill rule of N7Q-04Y-GSF was off by one update, and the
  first "solution" failed in the game because of it.
- **Killing everything is not always clearing.** In CP6-K23-27G all 70 targets can be killed easily, but Mario is then
  shut in. Follow the route through to the goal.
- **Ways round.** Try the doors, staying put, arriving early or late, and another way to kill. Each takes minutes to
  test and one that works ends the project. Going through a door makes the whole room again, even within one area: that
  can be the lock's trick (2DF-VK8-82H), and also a way to try the machine twice.
- **Can a person get there the same way twice?** If the game's dice matter, everything on the approach that uses them
  must come out the same for a human every time. Test it with a few sloppy variants of the route (LGN-544-TLF,
  "The approach, for a person").

## Measure the odds

Do not estimate them from the design. Try random inputs in the game and count.

**How.** Write a small script in the level's folder that turns a random input into a pad, or into changes to a copy of
the course (a block already gone, a shorter walk), and calls `run()` from `tools/try_input.py` for each. A try takes
15 seconds to start and then a second per 100 updates, so some hundreds run overnight, one at a time. Before trusting
a shortcut, compare it once with a played run of the same input: `same()` in that file has to report every update
equal. `LOCK_TRIAL_WARPS` (`recomp/run_trials.sh`) is much faster, for inputs that can be made by placing Mario.

**How many.** Until each part of passing has been seen about ten times. With fewer, say "roughly, and it could be ten
times off", and do not give a verdict yet.


- If no input passes, count the *parts* of passing (each kill, each place) and how often they occur together. Multiply
  only parts you have seen to be independent.
- Multiply by the number of possible inputs. If fewer than about ten winning inputs are expected, only the maker's own
  may exist.
- Take out what no person can do. Inputs exact to one update do not count.

Then look for structure, because it changes the odds by many powers of ten in either direction:

| Look for | Example |
|---|---|
| The dice are the same every time, so only *who gets which number* varies | N7Q-04Y-GSF: a claimed 72-bit lock fell in two days |
| Something slow that the input can steer over many cycles | N7Q-04Y-GSF: steering each Magikoopa's cycle came first, search second |
| Several checks one after another, with fresh input before each | LGN-544-TLF: solve one room, then the next. Costs add instead of multiplying |
| A try that can be given up early | 3V8-C74-BMF: ending hopeless tries gave a third more speed |
| Many different inputs that end in the same state | Test each state once |
| Many narrow checks after the last input | RRB-LMG-Q4G: 60 in a row at one in 12 each. Giving up early gets about ten deep. Hopeless by search |

## The verdict

**First, can the game itself do the search?** Multiply the odds by its own speed: 1,000 to 3,000 tries a day from
`try_input.py`, depending on how long the room runs, or some hundred thousand with a trial loop. If that is under a
week or two, search there. No copy is needed, stage 2 falls away, and every find is already half proved. Order the
inputs with the easiest to play first. Easy locks are often of this kind (2DF-VK8-82H, on a first look: about one
brick set in 500).

Otherwise it takes a copy and a search. Search time = 1 / (odds x tries a second), and the tries a second depend on the
player's own computer. Before the copy exists, estimate from locks that were done:

| Lock | One processor core | Apple M3 Pro (its graphics part) | NVIDIA RTX 3080 Ti |
|---|---|---|---|
| Timers and dice (N7Q-04Y-GSF, a whole try) | 8,400 | 165,000 | not measured with the same program |
| A room of bouncing, colliding bodies (3V8-C74-BMF) | 75 to 140 | not measured | 1,700 (tuned for weeks; 500 at first) |

`python3 -I tools/hardware.py --tries <1 / odds>` measures the first row on the player's computer and turns it into days,
and `--rate <tries a second>` does it for a speed you estimate. At 1,500 a second, one day is 1.3 x 10^8 tries.

| Expected search | Verdict |
|---|---|
| Up to about two weeks | Go |
| Two weeks to a few months | Go only if the player knows that and wants it. Say that the time is an average: it can take three times as long |
| Longer, and no structure found | Stop. Say what would change the answer |

The estimate is rough, and building the copy costs more of *your* work than the search does. Count which moving things
would have to be copied, and which are already done (table in `simulate.md`). A room of known parts is a far better
bet than one with several new ones.

Tell the player the verdict in the form of the example in `SKILL.md`, and wait for their answer. Write it into the
Status block with the figures behind it. If it is stop, set the stage to "stopped" and commit. A clear account of why
a level cannot be opened is a finished piece of work.
