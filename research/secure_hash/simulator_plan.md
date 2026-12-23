# Plan for a mechanism simulator

Written 2026-11-11. Follows `survey.md` (what the game offers) and `design_notes.md` (what a
hash lock needs). No game runs were made while writing it.

**Status after stage 0 (same day, `stage0_findings.md`):** the course writer, a micro-course
generator, a draft logging hook and several reverse-engineering helpers exist under `tools/` and
`recomp_hook/`. Stage 0 also answered most of stage 1 from the code, and one game run
(`toggle1`) then confirmed it: an ON/OFF hit sets a request, one request is applied per update,
and a toggle starts a 15-update cooldown that discards further hits. The same run showed that a
generated course loads. That rules out the bit-serial machine as a way to run a real cipher on
the global bit alone (`design_notes.md` section 5.2a) and moves the deciding question to
whether tokens can be XORed and copied locally. Sections 7 and 8 are marked up accordingly; the
rest is as first written.

**Status after the local-logic runs (`local_logic_findings.md`):** the local interactions work
(walkers bounce, shells destroy each other and walkers, a loaded Bill Blaster restores its
shell on a 190-update clock) and use no randomness, but one gate manages only 130 to 250
operations per attempt against about 9,000 needed for the smallest real cipher. The remaining
reasons to build the simulator are a toy proof of mechanism, or a precise packing study to see
whether 40 to 70 gates could ever share one screen. Neither leads to an uncrackable lock.

**Status after the compound-mechanics runs (2026-11-12, `compound_mechanics.md`):** about 80
more short runs. A stored bit (lying shell or pacing red Koopa) can be read by a walker without
being used up, a set bit reverses the walker from either side, a red Koopa set down on a plain
platform is a written bit, one shell clears a word and one toggle moves a word. Two cells chained with
catch ledges gave XOR in all four cases and, with one catch ledge, AND in all four. A column
of five cells gave one output bit of a Simon round correctly for all 32 inputs, at about 230
tiles and 900 to 1,280 updates a pass. Speeds are
measured (walker 0.5, shell 1.48, belts 1.0 and 2.0 px per update, additive). Walkers stay
live through the whole area height and about three tiles past the screen's sides; pipes and
Bill Blasters work only on screen. The machine worth simulating is now cells and probes
(`design_notes.md` section 5.2b), not gates on the global bit, and the first thing a simulator
would be for is the layout question: can one round's probes be routed to the bits they read
inside about 810 live tiles. On the measured size the answer is no (three columns fit, a round
needs thirty-two), so what a simulator would be for now is searching for a denser cell or a way
to step stored bits along a row. Two generator facts to keep: a conveyor belt is stored at its
left-end tile, and the game silently refuses a course with overlapping parts or with nothing
but blocks in it.

## 1. Purpose

`design_notes.md` ends on three unknowns that decide whether any real cipher fits in a course:

- **tau**: how many frames one serial step of a bit-serial machine takes.
- **M**: how many bits of live state can be kept loaded.
- Whether the "ON/OFF bit as accumulator" machine works at all.

No amount of reading settles these. The simulator exists to answer them cheaply, and then to
let circuits be designed, compiled to a course and tested automatically against a software
reference of the cipher.

It is a *lean* simulator in the sense of `locksim.py`: it models only the parts a design uses,
it contains no game code, and each part is admitted only after it reproduces the real game
exactly. It is not a general SMM2 emulator. The real game logic, through smm2recomp, stays the
ground truth.

## 2. What already exists

| Asset | Where | Use here |
|---|---|---|
| Lean simulator of one lock, validated draw for draw | `locksim.py`, `locksim.c` (`--check`, `--check-free`) | The pattern to follow: a small model, a log from the real game, a first-divergence report. |
| Real game logic on this Mac, scripted and traced | `reference/smm2recomp` (v3.0.3), `run_lock.sh` | Ground truth. About 99 updates per second per instance; a 30,000-update run is about five minutes plus boot. |
| Hooks into the recompiled game | `recomp_patches/lockhook.c`, `apply.sh`, `patches_append.py` | Logs every generator draw and selected actors' positions per player update. To be generalised (section 4). |
| Readers | `read_rng.py`, `read_act.py`, `read_trace.py` | Same record style for the new logs. |
| Pad scripts | `gen_pad.py`, `approach_warp.pad` | Input for runs; the clock is one line-unit per player update. |
| Course in, course out | `smm2_course_crypt.py` (decrypt and encrypt), `parse_course.py` (read), `edit_course.py` (delete objects) | The start of a course writer. Encrypting a fresh course is already possible; building one from nothing is not. |
| Course into the game | `make_title_mod.py` | Puts a `.bcd` in as the title-screen course. |
| Format reference | `reference/smm2recomp/docs/formats/smm2-course.md`, `smmfmt/smm2/course.py` and `enums.py` | Full layout, flag bits, track records, object ids. `course.py` has a reader and writer that the clone says round-trips byte for byte. Port what is needed; the repo convention is not to run downloaded scripts. |
| A second opinion on game behaviour | `reference/smm2recomp/core/crates/sim` (about 42,000 lines of Rust) and `core/crates/editor/src/rules.rs` | An independent, approximate reimplementation. Its comments tag each number as read from the binary, observed or guessed, and often give the address. Use it as a checklist and a source of addresses to decompile, never as truth. |
| Reverse-engineering tools | `re/tool.py` (disassembly, xrefs, strings, vtables), `re/decomp303.sh` (Ghidra, v3.0.3), `re/decomp.sh` (v1.0.0) | For every fact in section 9. |
| A community simulator | jankmaker.com, by Geitje (named in Psycrow's paste) | Not examined. A possible cross-check later. Nothing private should be sent to it. |

Addresses quoted from the Rust code have the form `0x71xxxxxxxx`: offsets into `main` plus
`0x7100000000`. Checked in stage 0: **some are v1.0.0 offsets and some v3.0.3.** The
switch-state timer is v3.0.3; the spawn, despawn, cull and track-junction addresses are v1.0.0.
`tools/match_fn.py` maps a function across versions; the mapped addresses are in
`stage0_findings.md` section 2.

## 3. The game model

### 3.1 Layers

| Layer | Contents | Notes |
|---|---|---|
| **L0 Clock and order** | One tick = one player update (the pad-script clock). Within a tick: global steps in a fixed order, then actors in a fixed order. | Order is observable behaviour: in N7Q's lock the Magikoopas act 15 down to 0. Every mechanism that has two things happen on one tick depends on it. |
| **L1 Tile grid** | Per cell: empty, solid, semisolid, one-way, dotted-line (red or blue), P block, brick, coin, hidden, note, donut, ice, spike. Events: break, collect, reveal, P swap, ON/OFF flip, kill on becoming solid. | Tiles are not actors, so this layer does not depend on the camera. |
| **L2 Global state** | ON/OFF bit; P timer; course timer; the area generator (xorshift128, fixed default state). | The generator is modelled only so that the audit in 4.3 can prove a design never depends on it. |
| **L3 Scheduled movers** | Track riders (track graph from the course's track records, speed, junction rule by ON/OFF, end caps); conveyors; snake blocks; autoscroll camera; liquid level. | Motion fixed by the level and the ON/OFF bit. No collision physics. |
| **L4 Dynamic actors** | One small state machine per type actually used: kicked shell, walking enemy, bob-omb, Thwomp, spawner (pipe, Bill Blaster, cannon). 32-bit float positions, gravity, wall and floor sensing, contact rules between actors, hits on switches and bricks. | The expensive layer. Add a type only when a design needs it. Compile the C version with `-ffp-contract=off`, as `locksim.c` is. |
| **L5 Loading** | Camera position; spawn zone; cull and despawn; re-arm; the exemption for things on tracks; the loaded-entity cap and what happens at it. | Decides how much state fits. |
| **L6 The player** | No general Mario model. For each input cell, a short validated list of the events Mario can cause and when, as a function of the pad script. | This is how `locksim` treats Mario: "the list of updates on which a bounce draws". Anything Mario does outside the model is found by fuzzing the real game (section 7), not by modelling him. |

### 3.2 Minimum model per mechanism family

| Family (from the survey) | Needs | Main unknowns |
|---|---|---|
| ON/OFF bit as accumulator: toggles, dotted-line routing | L0, L1, L2, and the carrier's actor model | When within a tick a hit takes effect; two hits on one tick; what else flips on the same tick. |
| Shell delay line and taps | L4 shell, L1 walls and switches, L5 cull box for sliding shells, shell-on-shell rules | Speed, bounce timing, exact periodicity, minimum spacing. |
| Track delay line, track clock | L3 tracks and junctions, L5 exemption | Whether a rider can hit a switch or be read at all; junction timing. |
| Conveyor transport | L3 conveyor, L4 actor on a belt | Measured: 1.0 and 2.0 px per update, added to the rider's own speed; nothing advances against a belt; riders (red Koopas included) are carried off an open end; things driven together at a closed end overlap; ON/OFF belts all reverse on the toggle. Open: the exact update of the reversal. |
| Stored bit and probe (added 2026-11-12) | L4 walker, lying shell, red Koopa ledge rule, walker-meets-walker and walker-meets-shell turn-round, L3 belts | Seen in single cells and in two-cell chains (XOR and AND, all four cases each). Open: the contact distance and the update on which the turn happens; a probe set down behind a pacing Koopa; chains with a red Koopa probe. |
| Walking-enemy logic | L4 walker, turn on contact, ledges | Answered: the draws at main+0x128712c are three per part at creation and nothing afterwards for Goombas, Koopas, shells and blasters. Walking speed 0.5 px per update. |
| Write-once tiles | L1 events; which actors break what | Order when two things reach a tile on one tick. |
| P state | L2 timer, coin and brick swap, P blocks | 540 or 600 frames; re-press behaviour. |
| Spawners and sinks | L4 pipe generator (delay, interval, retry, alive cap, blocked mouth, on-screen rule), L5 cap | Measured: first part on update 30; interval 60, 120, 180 or 240 by colour; 10 walkers alive per pipe but only one red Koopa or one lying shell; a blocked mouth does not stop it; nothing off screen. Bill Blaster with a shell: update 59, then every 190, one shell alive. Open: retry time after the alive one is removed; the loaded cap. |
| Input cell | L6 plus whatever Mario hits | Which timings are reachable by a player. |
| Comparator and exit | L1, Mario's path | Cheese. |
| Sequencer and end timer | L3 | Drift over 30,000 ticks. |

## 4. Validation against the real game

The standard is the one `locksim.py --check` set: the model and the game agree record for
record over a whole run, or the part is not admitted.

### 4.1 Micro-courses

Each test is a small generated course that isolates one behaviour, placed within the active
zone around Mario's start so that no approach is needed. Mario stands in a sealed box unless
he is the subject. Several test cells go in one course, because game runs are the scarce
resource.

Two things to settle first (stage 0):

- **Title-screen play or course play.** `AGENTS.md` lists as not established whether the title
  screen matches real course play (timer, clear condition, generator seeding). Either find how
  to start a given course in normal play in the recomp, or run N7Q's lock both ways once and
  compare logs.
- **Whether the game accepts a generated course.** It has a corrupt-course check; the recomp
  can bypass it (`RECOMP_ALLOW_BROKEN_COURSES`), but a course that needs the bypass is not
  evidence about a legal one. Generated micro-courses should pass the check unaided.

### 4.2 What to log

Generalise `lockhook.c` into a second hook file with one record stream per run:

| Record | Fields | How to get it |
|---|---|---|
| Tick header | pad position, buttons, ON/OFF bit, P timer, course timer, camera x and y | Read the globals each player update. The addresses have to be found (section 9). |
| Actor update | actor pointer, vtable (type), x, y, velocity, one or two state words, in the order the game updates them | Hook the common actor update dispatch instead of catching actors by their generator draws as `lockhook.c` does now. This also yields the update order. |
| Generator draw | as now: tick, return address, generator object, state, caller registers | Already implemented. |
| Tile event | tick, x, y, old kind, new kind, cause | Hook the block-hit and tile-set paths. |
| Spawn and despawn | tick, type, x, y, reason | Hook the spawn and cull functions (candidate addresses in section 9). |
| Switch hit | tick, which switch, by which actor | From the block-hit hook. |

Positions in v3.0.3 are floats at +0x230 and +0x234 of the actor [repo]; the other offsets are
to be found per type.

### 4.3 What a pass looks like

For a micro-course and a set of pad scripts (at least 20 random ones for anything Mario
touches; one is enough for autonomous cells):

1. **Tick-for-tick equality** of every modelled quantity for the whole run: the global bits,
   each modelled actor's type, position (bit-exact floats) and state, every tile event, every
   spawn and despawn. The checker reports the first divergence: tick, actor, field, expected,
   got.
2. **Generator audit.** List every draw site seen. A pass is either no draws, or draws only at
   sites shown to be cosmetic, with no behaviour-affecting consumer on the same generator. The
   lean model of a hash design then needs no generator at all.
3. **Nothing unmodelled.** No actor type and no tile event appears in the game log that the
   model lacks.
4. **Soak.** Three full-length runs (30,000 ticks) for anything periodic, to catch float drift
   and rare orderings.

### 4.4 Cost and priority of game runs

A full-length run is about five minutes of one instance. A laptop locked up under
eight instances; `recomp/run_course.sh` already runs one hidden instance at utility QoS and nice 19.
Keep that: one instance at a time, low priority, and ask whoever's computer it is before a batch.
Plan on tens of game runs per stage, not thousands. All bulk testing happens in the lean
simulator.

## 5. Component library and netlist

A design exists in three forms, each checked against the next.

| Form | What it describes | Checked against |
|---|---|---|
| **Logical netlist** | The bit-serial machine: registers (delay lines with a length and tap positions), and for each step which taps toggle the global bit, which token is routed by it, what is written. Cycle-accurate, no geometry. | A software reference of the primitive (for Simon, the test vectors in the specification). |
| **Timed physical netlist** | Cell instances with positions, ports and frame-exact latencies; every token must reach every station on its scheduled tick. | The logical netlist, by running both on the same inputs in the lean simulator. |
| **Course** | Tiles, objects and tracks in the game's format. | The real game, through the recomp. |

### 5.1 Cells

A cell is a small validated pattern of tiles and objects. Its definition file carries:

- name, version, game styles it works in;
- footprint and the tile, object and track records to place;
- ports: position, direction, token type;
- timing: latency in ticks for each path, the window relative to the machine's clock in which
  a token may arrive, minimum spacing between tokens;
- global effects: whether and when it toggles or reads the ON/OFF bit;
- resources: counts against each editor counter (enemies and gizmos, blocks, terrain, tracks,
  one-way walls) and the number of loaded entities it holds;
- a behavioural function for the logical simulator;
- its validation record: micro-course, run ids, date, game version, draw sites seen.

Cells the accumulator machine would need, as a first list: straight and folded delay line; fold
with a tap (the token reflects off a switch, so the global bit takes the XOR); route by the
global bit (dotted-line block or Y-junction); merge; write (send a carrier down one of two
rails); source and sink; hold and release; input window (Mario may or may not hit a switch);
compare one bit, in an expect-0 and an expect-1 variant; poison latch (a write-once tile that
closes the exit); phase clock; start and stop sequencer.

### 5.2 Netlist format

A plain data file (JSON or TOML), written by a small Python builder so that a circuit is
described once. A sketch, to fix ideas only:

```json
{
  "design": "nlfsr8-toy",
  "style": "MW",
  "clock": { "period_ticks": 40, "phases": ["set_and", "accumulate", "write", "clear"] },
  "registers": [
    { "name": "x", "length": 8, "cell": "shell_line", "taps": [0, 1, 3, 7] }
  ],
  "step": [
    { "phase": "set_and",    "toggle": ["x@1"] },
    { "phase": "accumulate", "toggle": ["x@0", "x@3"], "route": { "token": "x@7", "tap_if": 1 } },
    { "phase": "write",      "write": "x@in" },
    { "phase": "clear",      "toggle_written": true }
  ],
  "io": { "input_bits": 8, "compare": "0xA7", "steps": 200 },
  "budget": { "loaded_entities": 40, "ticks": 9000 }
}
```

The compiler turns this into:

1. a logical model for exhaustive or random testing against the reference;
2. a placement: cells chosen, positions assigned inside the active zone, path lengths padded so
   that the timing constraints hold;
3. a decrypted course, then a `.bcd` through `smm2_course_crypt.py encrypt`;
4. a resource report against every limit in the survey, failing the build if one is exceeded;
5. a blueprint a person can follow in the real editor (section 8, stage 7).

**One source of truth.** The lean simulator loads the same decrypted course file the game
loads, through the same parser. The thing validated is then the thing compiled, and the
simulator can also be pointed at courses made by hand or downloaded.

## 6. Automated test loop

| Level | What runs | What is compared | Volume |
|---|---|---|---|
| 1. Logical | Logical netlist on random inputs | Output against the software reference of the primitive | Millions of cases |
| 2. Physical | Lean simulator on the compiled course, random inputs | Final comparator state against the reference; per-tick invariants | Thousands of full runs |
| 3. Adversarial | Lean simulator with pad scripts outside the protocol: early, late, missing, repeated and continuous input | Either the machine computed the cipher on some well-defined key, or the lock stayed shut. Any clear without the key is a finding. | As much as compute allows |
| 4. Real game | A handful of recomp runs per design revision | The right key clears; keys one bit off do not; the game's log equals the lean simulator's tick for tick | Tens |

Per-tick invariants at level 2: tokens are conserved; no two tokens closer than the minimum
spacing; the global bit is back at zero at the end of every step; no token is inside a block
when it turns solid; every actor is inside the active zone; the loaded count is under the cap;
no behaviour depends on a generator draw.

Level 3 is where the lean simulator earns its keep twice over: the same speed that lets an
attacker search lets the designer look for faults and cheese first. It only finds what the
model contains. Glitches outside the model need play-testing in the real game and, in the end,
exposure to the community.

Regression: every cell keeps its micro-course and the game log it passed against (logs live
under `extracted/`, which is git-ignored, with a manifest). When the simulator changes, all
cells are re-checked against the stored logs without new game runs.

## 7. Staged roadmap

Cheapest informative step first. Each stage ends with a number or a yes/no that changes what
comes next.

| Stage | Question | Work | Game runs | Ends with |
|---|---|---|---|---|
| **0. Groundwork** | Can we make a course and watch everything in it? | Port a course writer (from the format doc and `parse_course.py`); a micro-course builder; find the ON/OFF bit, the P timer and the actor update dispatch in the v3.0.3 decompile; write the general hook; settle title play against course play. | One or two short runs | A generated one-screen course loads, and its log lists every actor each tick. |
| **1. The global bit** | Does the ON/OFF bit behave as an XOR accumulator? | One micro-course: shells hitting switches at controlled ticks, including two on the same tick; dotted-line blocks, a Y-junction and a conveyor as observers; a token standing in a block that turns solid. | One or two runs of about 2,000 ticks | The toggle rule, its latency in ticks, and the same-tick rule. If two same-tick hits do not count twice, the schedule must forbid them; if the flip is not uniform across readers, the accumulator idea needs rework. |
| **2. Carriers** | How fast and how exact is each carrier? | Kicked shell in a box, walker, track rider, conveyor: speed, bounce and turn timing, float exactness over a full-length run, cull distance, generator audit. | A few full-length runs | A validated actor model per carrier and a lower bound on tau for each. |
| **3. Capacity** | How many bits can stay loaded? | Fill the active zone with tokens; push past 100; find which types count and what happens at the cap; longest delay line that survives 30,000 ticks; minimum pitch. | A few runs | M, the usable state size. |
| **4. One bit-step** | Does tap, route and write close into a working loop? | A closed loop computing an 8- to 16-bit non-linear shift register for a few hundred steps, compared with software tick for tick. | Several runs | The measured tau. The accumulator machine is shown to work, or shown not to. |
| **5. Input and sealing** | Can a player load bits without being able to disturb the machine? | The input-window cell with Mario; random and adversarial pad scripts in the real game. | A few tens of runs | A validated player-event model for that cell, or a redesign. |
| **Decision** | What fits? | Put the measured tau and M into `design_notes.md` section 5.2. | None | One of: build the toy (rank 1a); go for Simon32/64 with two blocks (rank 1); stop and write up why not. |
| **6. Full design** | Does the chosen cipher run end to end? | Full netlist, compile, levels 1 to 4 of the test loop. | Tens of full-length runs | A course that clears with the key and not without it, in the real game logic. |
| **7. Into the real game** | Can it be uploaded? | Rebuild from the blueprint in the real editor and pass the clear check. | On the console | An uploaded level. Depends on the decisions in section 9. |

Stages 1 to 3 are independent once stage 0 is done and could share micro-courses.

Where this stands after stage 0:

- **Stage 0: done.** A generated course (`toggle1`) loads and plays in the game. The hook is
  drafted but not installed; title play against course play is open.
- **Stage 1: answered from the code and confirmed by the `toggle1` run.** Toggle rule: one per
  update, 15-update cooldown, hits during the cooldown dropped; 20 timed hits behaved exactly
  so. Still to observe: the latency of a hit in updates (four or fewer), and that junctions and
  conveyors change with the blocks.
- **Stage 4 changes meaning.** A closed loop on the global bit is now known to be limited to
  about 2,000 toggles, so it can only ever be the 16-bit toy. Build it only if a proof of
  mechanism is wanted for its own sake.
- **A new stage takes its place as the deciding one: local logic.** Can two token streams be
  XORed, and a token copied, reusably and without the global bit? Candidates to test, one
  micro-course each: two kicked shells meeting; a pipe whose spawn is blocked by a passing
  token; walking enemies meeting. Measure tokens consumed, frames per operation, and whether
  the generator is touched. If none works, the project stops at the toy.
- **After the compound-mechanics runs the deciding question has moved again.** Local logic
  works and is cheaper than assumed (stored bits read in place, one probe per round bit). What
  is not known is whether a round can be laid out: sixteen probes each visiting five stored
  bits, three probes per bit, inside about 810 live tiles with every pipe on screen. That is a
  packing and timing problem, which is what a simulator is good for. The chain of two cells
  and the AND arrangement have since been run and work, and so has a five-cell column (one
  Simon round bit, all 32 inputs). A three-tile cell turned out to be impossible with drop-in
  entry: a walker lands about 0.7 tile past the ledge it left. The next game runs, if any, are
  a four-tile cell with a pipe-dropped shell, several probes following one another down a
  column, and anything that might move a row of stored bits one place.

## 8. First experiments

1. **Find the state.** Done in stage 0: the ON/OFF byte, its request flag and cooldown, and the
   P timer are located (`stage0_findings.md` section 1). The actor update dispatch is not; the
   despawn check stands in for it in the hook draft.
2. **Make a course from nothing.** Done as far as it can be without a run: `tools/course.py`
   round-trips 181 courses and `tools/microcourse.py toggle1` builds a course the repo's
   decryptor accepts. Loading it in the game is the next item.
3. **The toggle test** (`tools/run_micro.sh toggle1`). Done, one 35-second run: the generated
   course loads, and the 15-update cooldown read from the code is what the game does
   (`stage0_findings.md` section 7). Read from screenshots, with no hook.
4. **Local XOR and copy** (the deciding experiments). Done in five short runs
   (`local_logic_findings.md`): a Bill Blaster loaded with a Buzzy shell is the launcher;
   shells annihilate, shells kill walkers, walkers bounce; a blocked pipe mouth does not stop a
   pipe. The gates exist; their throughput is the problem.
5. **Shell in a box for 30,000 ticks** (stage 2). Gives the fastest carrier's speed, its
   periodicity, and whether it draws from the generator.
6. **Count to the cap** (stage 3). Spawn tokens until something refuses; gives M.

Items 4 to 6 need on the order of ten runs.

7. **Compound mechanics.** Done in about 80 short runs (`compound_mechanics.md`): read
   without destroying, the mirror-image read from the other side, write by setting down a red
   Koopa, word clear, word move, belts, clocks, the bob-omb and P-switch channels, and where
   parts stay live. Item 5 is partly covered (speeds); item 6 (the loaded cap) is still open.

## 9. Open questions

### Facts to establish by reverse engineering or measurement

| # | Fact | Where to start |
|---|---|---|
| 1 | Does title-screen play match course play (timer, clear condition, generator seeding)? | `AGENTS.md` lists it as open; the recomp's course and editor mods under `reference/smm2recomp/recomp/games/smm2/mods/`. |
| 2 | Updates per timer count, and the exact tick of time-up. | A trace of the timer global; `read_trace.py`. |
| 3 | Where the ON/OFF bit lives and when in the tick a hit takes effect; same-tick hits; whether blocks, junctions and conveyors flip together. | **Mostly answered in stage 0:** byte +0x2a of the object at main+0x2bf8d58; one toggle per update; 15-update cooldown. Still open: latency of a hit, and simultaneity across readers (the `toggle1` run). |
| 4 | P timer length (540 or 600) and re-press behaviour; whether P state crosses areas. | **Answered in stage 0 from the code:** 540, restarted by a press while active; one object for the course. The second timer at +0x24 is not understood. |
| 5 | The actor list and update order; the dispatch function. | Known Magikoopa state functions in `AGENTS.md` (for example main+0x11328c0); walk up their callers with `re/tool.py xref`. |
| 6 | Spawn zone, cull box, despawn margin, re-arm; the exemption for things on tracks. | **Partly measured (`m12b`, `m12c`):** with a still Mario, walkers are created and running through the whole height and about three tiles past the screen's sides, which fits the 47 px and 1000 px figures. Pipes and blasters do nothing off screen. Despawn and re-arm are not measured. The Rust code cites `0x71003fbbc0`, `0x71003fcb90`, `0x7100002d30`, `0x7100792c90` (v1.0.0 offsets) and gives 47 px, 31 px, 48 px, 80 px and 1000 px. Stage 0 mapped three of them to v3.0.3: main+0xe3f9a0, main+0x8d98c0, main+0x1294a80. The constants are still to be checked. |
| 7 | The loaded-entity cap: where it is enforced, which classes are exempt, what a refused spawn does. | Community figure 100, winged coins exempt (survey 2.3). Stage 3. |
| 8 | Which carriers draw from the generator, and whether any draw affects behaviour. What draws at main+0x128712c (three draws every 190 updates in N7Q's runs)? | **Answered:** three draws when any part is created (Dry Bones two more), none afterwards for walkers, shells, belts, blasters or pipes in about 60 runs. In N7Q it is very likely the shot of the Bill Blaster at (70,12) being created. |
| 9 | Kicked-shell constants and contact rules: shell on wall, switch, brick, shell, walker; order when two happen on one tick. | Stage 2; the Rust `actors.rs` as a checklist. |
| 10 | Track follower and junction rules. | The Rust `track.rs` says it mirrors the game's cell grid and templates; `docs/formats/smm2-course.md` for the records. |
| 11 | Pipe generator timings by colour, alive cap, blocked-mouth rule, on-screen rule. | **Measured**, see section 3.2. Retry time after the alive part is removed is open. |
| 12 | Kill-on-solidify: exact tick and which actor states are immune. | N7Q: P blocks solid on 10103, dotted-line on 10105; a hidden Magikoopa survived [repo]. |
| 13 | What the corrupt-course check validates. | `reference/smm2recomp/recomp/games/smm2/mods/relax.py` gives main+0x17BB9C0 (a save-file integrity check, as is main+0x1698a80). Observed on the title screen: a course with overlapping parts, or with nothing but blocks, is replaced by the blank course without a message. The code that decides this is not located. |
| 14 | Which behaviour set a new course gets, and whether "local patch" behaviours keyed on the course's recorded version matter to any cell. | Header fields 0x14 and 0x30 (`docs/formats/smm2-course.md`). |
| 15 | Is an input replay of the clear check stored or uploaded? | The replay key table in the JiXiaomai repository; strings and xrefs in `main` around the upload path. This decides whether a secret can stay secret at all. |
| 16 | Which game style suits best: fewest generator couplings, best carriers. SM3DW has clear pipes and blinking blocks but no tracks. | Stage 2 audits, per style. |
| 17 | Can slowdown change the simulation? | Presumed not (frame-stepped); check that the recomp's unpaced mode and paced mode give identical logs. |

### Decisions to make

| # | Decision | Why it matters |
|---|---|---|
| A | Must the level be enterable by hand, or is scripted input acceptable? | Hand entry costs 4,000 to 8,000 frames of a 30,000-frame budget and sets the input clock. Scripted entry is treated as TAS by the community. |
| B | May a generated course be put on the console, or must it be rebuilt by hand in the editor? | `edit_course.py` says edited files are never for upload. A machine with hundreds of precisely placed parts is a long hand-build; injecting files is a different kind of act and carries account risk. |
| C | Is a proof-of-mechanism at toy size worth building if 64 bits turns out to be out of reach? | Decides what happens at the decision point. |
| D | Go-ahead and limits for game runs. | Each stage needs some; they must stay at one instance and low priority. |
| E | May the clone's Rust simulator be built, or only read? | The repo convention is not to build cloned repositories without a go-ahead. Reading is enough for this plan. |
| F | Where should the new code live? | The other session is working at the repository root. A new top-level folder would keep the two apart. |
