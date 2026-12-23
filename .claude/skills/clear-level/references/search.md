# Stage 3: search

The copy is exact (the gate in `simulate.md`). Now it has to try a great many inputs on whatever hardware the player
has. If the verdict was to search in the game itself, there is no copy: loop over the inputs with `tools/try_input.py`
in the background, and take from this file only "What a long search needs" and "Reading the results".

## What does the player have?

Do not ask them for model numbers. Look:

```bash
python3 -I tools/hardware.py --model levels/<ID>/portable/lock.c --tries <1 / the odds>
```

It lists the processor and every graphics card, times the real model on each, and says how many days the expected number
of tries takes. It also names what is in the way (a missing driver, no compiler) and how to fix it. Then ask one question:
"Is there another computer in the house I could use, perhaps a gaming PC?" If there is, the script runs there too, and
so does the package below.

Every kind works, because the graphics card's own driver compiles the model (OpenCL):

| They have | What happens |
|---|---|
| A graphics card of any make, NVIDIA, AMD, Intel, or an Apple chip | The search runs on it. Nothing to install but the ordinary driver |
| No usable card | It runs on the processor, on the fast cores but one. Expect roughly a tenth or less of a card's speed |
| Several computers | Each takes a part of the range (`--part 1/3`, `2/3`, `3/3`) |

Checked so far: an Apple M3 Pro, card and processor, with identical results on every try. **NVIDIA, AMD and Intel cards,
Windows and Linux have not been tried with these tools.** `check` below is there to find a difference before it costs
anything, so never skip it on a new computer.

### If it is not enough

Turn the time into one of three answers, and say it plainly:

- **Up to about two weeks:** go. Nobody has to buy anything.
- **Weeks to months:** first make it cheaper. Find a better structure (stage 1), give up tries earlier, tune the model.
  A factor of three there is common and costs nothing. Then more hardware: a borrowed gaming PC for some weeks, or
  a friend who runs the package. A card's speed on a lock goes roughly with its number of units times its clock, which
  `hardware.py` prints for the one they have, so the factor can be estimated before anybody spends money.
- **Years, even with a good card:** it is a "stop". Do not let anyone buy hardware for that.

If the player asks what to buy, look up current models and prices then; anything written here would be out of date. What
matters: a graphics card and not a processor, units times clock per unit of money, 8 GB of memory or more, a power supply
and case that take it. A used card one or two generations old is usually the best value. Say what the search time would
become, that it is an average with bad luck possible, and that a lock can turn out to have no answer. Never press it:
for one level it is seldom worth it.

## Running it

```bash
M=levels/<ID>/portable/lock.c
python3 -I tools/lock_search.py $M check            # processor and card give the same scores on 2,048 inputs: must pass
python3 -I tools/lock_search.py $M bench            # tries a second of each device
python3 -I tools/lock_search.py $M run --out extracted/levels/<ID>/search.txt --count <N>
```

- `run` goes through the inputs in order, appends to its file, and goes on from the last `NEXT` line when it is started
  again. It stops at the end of a batch when `<file>.stop` appears.
- **Start it detached** (`nohup ... &`), so that it goes on when this session ends.
- **On another computer:** `python3 -I tools/pack_search.py $M search.zip --count <N>` makes a zip for a USB stick or
  shared drive. The person unpacks it and double-clicks `start.cmd` (Windows) or runs `sh start.sh`. It checks itself
  first, needs only Python, and leaves `results.txt` to bring back.
- **Kind to the computer.** It is the player's. `--rest 1` runs a card at half speed, cool and quiet; `--threads` limits
  the processor. A home PC with both at full load can overheat or crash; one used here did so several times.
- **It will stop some day:** an update, a power cut, sleep. After a restart nothing starts by itself. Tell the player to
  turn sleep off while it runs, if they are willing, and that starting it again loses at most one batch.
- **Write it down** in the Status block: where it runs, what range, how to see progress, how to stop it, how to go on.

Check on it when a session starts, not in a loop. Tell the player in one or two sentences: "It has tried 40 million of
about a billion, and nothing yet. That is normal at this point."

### When counting through the inputs is not enough

`lock_search.py` counts through a fixed order. That fits when an input is a set of choices made at the start. When the
player chooses again and again and progress can be scored on the way, a beam search finds what counting never would: keep
many partial inputs, extend each by one choice, drop the worst. `levels/N7Q-04Y-GSF/locksteer.c` does that on a processor
and `levels/N7Q-04Y-GSF/gpu/lockgpu.cu` on an NVIDIA card. Its model part can be the same C file.

The two older searches are in CUDA, which only NVIDIA cards run and which needs a compiler installed
(`levels/N7Q-04Y-GSF/gpu/README.md`). Use that route only if the portable build turns out much too slow on an NVIDIA
card, and look up the card's `-arch` for the build line. Ask before downloading a toolkit.

## What a long search needs

Each of these was learned the hard way:

- **Go through the inputs in a fixed order** and print the next position after every batch. Then no input is tried
  twice, the search can go on after a crash, and "what has been covered" has an exact answer. Random draws with new
  seeds once repeated the same population for 20 runs.
- **Easiest to play first:** fewest blocks, no dice, no exact timing. A win found early is then also one worth having.
- **Give up a try as soon as it cannot win,** and do not test two inputs that lead to the same state.
- **Print** a `PROGRESS` line per batch (tries, tries a second, tries given up, how close the best ones came) and a line
  for each candidate and near-win. Append to a file. Near-wins at the expected rate are the sign that all is well.
- **Stop** at the end of a batch when told to, and keep a batch under about a minute.
- **Same result on both:** run the same few hundred inputs on the processor and on the card, and require identical
  results before every long run and after every change.

- **Changing the program while it runs:** put everything on the other computer first, then let one script there stop the
  old one, check the new one, start it, and go back to the old one if the check fails. A connection that drops between
  "stop" and "start" otherwise leaves the card idle.

## Reading the results

- **A candidate:** go to `prove-and-teach.md` now. Let the search run on until the game has confirmed it. The first
  win may be hard to play, and a second one nicer.
- **Near-wins:** play some of them in the game. If the game disagrees with the copy, stop the search and go back to
  stage 2. That is the cheapest warning you will get.
- **Nothing after the expected time:** still normal. The chance of nothing is 37% after one expected time, 14% after
  two and 5% after three. At three, suspect the copy or the odds before the luck: repeat the gate in `simulate.md` with
  fresh inputs, and recompute the odds from how often each count was reached.
- **All inputs tried and nothing:** then no input of that kind opens the lock, as far as the copy is exact. Look at the
  tries it gave up, then at kinds of input left out (timing, a different route). Then tell the player where it stands.
