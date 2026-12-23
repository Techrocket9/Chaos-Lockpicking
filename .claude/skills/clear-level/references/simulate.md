# Stage 2: build the fast copy of the lock

The game runs a try in seconds. A search needs thousands of tries a second. So you write a small program that holds
only the parts the lock uses and gives **exactly** the game's result. This is the longest and hardest stage, and most
of the player's waiting happens here. For the player: "I'm building a stripped-down copy of the locked room. Nothing
for you to do."

Read first: `levels/3V8-C74-BMF/sim/README.md` (section "Method") for a room of bodies that move and collide, or
`levels/N7Q-04Y-GSF/README.md` ("Lean simulator") for a lock of timers and dice.

To see a finished one work (a few seconds, no game files needed):

```bash
mkdir -p extracted/simtest
clang++ -O2 -ffp-contract=off -std=c++17 -x c++ -w -o extracted/simtest/chsearch levels/3V8-C74-BMF/sim/chsearch.cu
extracted/simtest/chsearch one 23c0120065 0086090588 0000000000   # the win (13 of 13, dead 5), a near-win, no input
python3 -I tools/lock_search.py levels/N7Q-04Y-GSF/portable/lock.c check                # the portable kind, on every device here
```

## Why exact, and not close

In a chaotic lock a tiny error grows until the result is unrelated. While the copy of 3V8-C74-BMF was right on 25 to
37% of whole tries, every near-win it reported was wrong. Going from there to 99% took most of the project. A search
before then would have been wasted, and part of it was.

So **port the game's code; do not fit rules to what you see.** A rule guessed from logs reaches 99.9% of single updates
and stalls there, because each unread corner costs whole tries.

## How to work

1. **List what has to be modelled:** the moving things between the last input and the check, and what they touch. Leave
   out whatever cannot change the result (sound, sparkles, Mario once he is only waiting).
2. **Check what exists** (table below). Copy a part into the new level's `sim/` folder with its notes, and take out
   the old course's layout.
3. **Find the functions.** For each kind of thing, list every game function entered during its update (in a trial:
   `LOCK_TRIAL_FNPROF`, used by `--fnprof` in 3V8-C74-BMF's `oracle.py`). Keep the list in a file with a status for
   each: ported, irrelevant (why), partial, unread. `functions.tsv` and `inventory.py` in that level's `sim/` are the
   example. That list is the measure of progress, not how many checks pass.
4. **Read a function once, in full,** and write down what it reads, writes and decides. Then port it operation for
   operation. `sh re/decomp303.sh 0x<address>` gives C-like code for the game version that runs here (3.0.3), and
   `SMM2VER=v3.0.3 .venv/bin/python -I re/tool.py` finds callers and disassembles (without `SMM2VER` it reads 1.0.0).
   The addresses in logs and hooks are for 3.0.3. In `AGENTS.md`, "Reverse engineering the game binary" lists 1.0.0
   ones. The code stays in the player's own copy: write down what it does in your own words, never paste it into the repo.
5. **Measure, find the first difference, read the code there, port, repeat.**

### Form

- **One C file, written against `tools/lock.h`,** in `levels/<ID>/portable/lock.c`: fixed-size state, no allocation, no
  library calls beyond basic math, single-precision floats only. The ordinary compiler builds it for the processor and
  the graphics driver builds the same file for the card, whatever make it is, so the two cannot drift apart.
  `tools/lock_search.py <model.c> check` proves it. `levels/N7Q-04Y-GSF/portable/lock.c` is a finished one: copy its
  shape. (The older models are headers for a CUDA build. They still serve as sources to copy parts from.)
- No fused multiply-add, except `fmaf` exactly where the game fuses. The tools set the compiler options.
- Keep what is true of the game apart from what is true of this course (walls, objects, times). The next lock will
  want the first half.

## Parts that exist

| Thing | Where | Notes |
|---|---|---|
| Magikoopa: timers, teleports, dice | `levels/N7Q-04Y-GSF/portable/lock.c`, `locksim.c` | The places it can land are that room's |
| Parachute Bob-omb, note-block bounce | `levels/3V8-C74-BMF/sim/bob.h`, `bob.md` | |
| Springs and P-switches lying loose | `item.h`, `item.md` (same folder) | |
| Swinging claws, carriers on straight tracks | `claw.h`, `claw.md` | |
| Collision with the course | `solid.h`, `solid.md` | The shapes are generated from a memory dump of that room |
| Things hitting each other | `hit.h`, `hit.md` | Only the pairs in that room |
| Crushing by blocks that turn solid | `crush.h`, `crush.md` | |
| Loose coins, and the order of a whole update | `chamber.h`, `chamber.md` | |
| Seesaw; Super Stars | `levels/RRB-LMG-Q4G/seesaw.md`, `star_rule.py` | Measured laws, not a port |

Anything else (Thwomps, Lava Bubbles, Goombas, saws, water) has to be ported from scratch. Say so in the verdict's
estimate.

## Data from the game to check against

- `LOCK_MEM_OUT` with `LOCK_MEM_IDS` saves the memory of chosen things after every update of a run. Compare field by
  field.
- `recomp/run_trials.sh` with `LOCK_TRIAL_WARPS=1` runs many short tries from one start and prints a result for each.
  Its other mode (a list of blocks) is specific to 3V8-C74-BMF, so a new kind of input needs a small addition to
  `recomp/patches/lockhook.c`. After changing that, run `bash tools/setup_lab.sh build` again.
- `levels/3V8-C74-BMF/oracle.py` (ask the game for a given input) and `memtrace.py` (read the memory saved from it)
  are the worked example. The `*_check.c` programs in that level's `sim/` compare each part with it.

## The gate: do not search until all of this holds

Work down the list. Each line catches errors that the one before lets through.

1. **One step.** From the game's state at update n, the copy gives the game's state at n + 1, for every thing and every
   update of several runs.
2. **Free-running.** From the start state alone, it stays identical to the end.
3. **Whole tries.** On **fresh random inputs of the kind the search will try**, it gives the game's result on at least
   98%. Use several hundred that were never used while fixing. Write down the figure and the date.
4. **The start state comes from a played run.** Take it from a run where Mario walked there, not one that was warped
   or started by a tool. In 3V8-C74-BMF the dice were 106 draws off for this reason, and weeks of searching had to be
   repeated.
5. **All builds agree.** `python3 -I tools/lock_search.py <model.c> check`: processor, graphics card, and a build with every
   variable cleared first. An uninitialised variable once made a Mac and a graphics card disagree on 5% of inputs.
6. **It can find something.** Give it an easier version of the lock (fewer kills needed), or an input the game has
   shown to come close, and see it report that. A search that cannot find a known answer will not find an unknown one.

Where the copy meets a case it has no rule for, it should raise a flag and give up on that try, never guess. Count how
often that happens: tries given up are inputs the search will never judge.

If the agreement will not rise, the cause is nearly always a function nobody has read, or something that acts on the
room and is not in the model. Go back to the list in step 3 instead of adjusting numbers.

## Hand over

Record in the level's README: the agreement and how it was measured, the tries a second on this computer, what the
copy does not cover, and the exact build commands. Update the Status block, commit, and go on to `search.md`.
