# The chamber simulator (3V8-C74-BMF)

A fast, exact model of the lock's chamber, to replace the game for the search (about 10^8 inputs are needed; the
game does 4 a second). Plain C in headers, so the same code builds for the CPU and for CUDA. Started 2026-11-14.
Read the level's `../README.md` first ("The lock", "Reading a run", "Reference traces for the simulator").

## What has to be modelled

From update 2,197 (the big Bob-ombs' explosion, which drops the chosen items) to update 4,930 (the P-switch fires
and every Bob-omb overlapping a coin is crushed). Tiles are 16 px; positions are in px with y up; an actor's
(x, y) is the middle of its feet. Updates are numbered by the pad-script position, as in every trace.

| Actor | Profile | How many | Notes |
|---|---|---|---|
| Parachute Bob-omb | 136 | 5 | Spawn on update 2,258 at tiles (12.5..16.5, 98). Their deaths are the lock's output. |
| Swinging claw | 28 | 2 | Anchor rides the track rectangle; the hand swings; each starts holding a spring. |
| Spring | 48 | 2 + chosen | The claws' two, plus one per chosen block of row 123 (tile x 4..22), dropped from row 124. |
| P-switch | 49 | chosen (+1) | One per chosen block of row 121, dropped from row 122. (The one on the track at (26.5, 87) only fires at 4,930.) |
| Carrier (winged sideways spring on track) | 70 | 2 | Undisturbed: 1.5 px a update round the rectangle x 5.5..21.5, rows 84..92, lap 510. |
| Note-block bounce | 36 | short-lived | Made when something lands on a note block (floor row 83, x 3..23). |

Fixtures that do not move: ground (walls x <= 2 and x >= 24, floor row 82), the 21 note blocks, one-way walls
(ceiling at rows 98..99; a column at x = 4, rows 83..88), 15 coins (not solid; 13 start frozen = solid until a lava
bubble melts them, all melted by update 2,370). `course_map.load()` in `tools/course_map.py` reads all of it.

**Exact means bit-identical.** The system is chaotic: one float differing in its last bit changes where every
Bob-omb is a few hundred updates later. Each rule has to reproduce the game's float32 arithmetic, operation for
operation (and `fmaf` exactly where the game's code has a fused multiply-add: the recomp's generated C shows them).

## Reference data from the game

`extracted/levels/3V8-C74-BMF/runs/ref_trace/` (git-ignored; made by `../oracle.py`, which runs the real game code):

- `<name>.live`: every live actor after every update, 2,197..4,946 (`tools/read_live.py`: serial, profile, x, y, vx, vy).
- `<name>.mem`: the first 0x1000 bytes of every actor of profiles 136, 28, 48, 49, 70, 36 after every update
  (`../memtrace.py`: `load(path)[serial].f32(off)` and so on; run it as a script to list the words that change).
- Inputs there: `0000000000` (no blocks), `0000000001` (one spring, from tile x 4), `0000080000` (one P-switch, from
  tile x 4), `1001000041` (springs 4, 10; P-switches 9, 21: the 20/24 input), `0000441002`, `0110820000` (five blocks
  each). A name is 10 hex digits: springs for tile x 4..22 in bits 0..18, P-switches in bits 19..37.
- `fn<ID>.txt`: every game function entered inside one update of an actor of that profile, with counts over one
  trial (`7000000000 + main offset`, count). Functions entered rarely are the event handlers.
- More: `.venv/bin/python -I levels/3V8-C74-BMF/oracle.py <tag> --dump 136,28,48,49,70,36 <name> ...` (see its
  header; `--len 0x2000` for longer records, `--fnprof ID`). **One game instance at a time per worker**, and use your
  own `<tag>`. Do not rebuild the recomp or edit `recomp/patches/`: others are using the same build.

Actor layout (v3.0.3): +0x00 vtable, +0x30 serial, +0x38 profile (-> +0x10 id), +0x230 x, +0x234 y, +0x23c vx,
+0x240 vy, +0x304/+0x308 the previous position, +0x310/+0x314 a copy of the position, +0x404 a counter that goes up
by one a update, +0x520.. flag words, +0x560/+0x564 the last displacement. Serials are given in creation order; in
the no-blocks trial the Bob-ombs are 221..225, the claws 228 and 237, their springs 229 and 238, the carriers 258
and 260.

## Reading the game's code

All addresses are offsets into `extracted/v3.0.3/main.elfless.bin` ("main+").

- `SMM2VER=v3.0.3 .venv/bin/python -I re/tool.py dis|func|xref ADDR` (capstone).
- `GHIDRA_PROJ=extracted/ghidra_quick303_<you> sh re/decomp303.sh 0xADDR ...` -> `extracted/decomp303/<addr>.c`
  (Ghidra pseudo-C; give `GHIDRA_PROJ` a folder of your own, Ghidra locks its project).
- `reference/smm2recomp/recomp/generated/smm2/main/*.c`: the recomp's C for every function, `f_70<addr>`, one line
  per instruction. Slower to read but exact, and it shows fused multiply-adds and rounding as the game does them.
- Each actor's per-update function is its vtable slot +0x48: Bob-omb 0x128acc0 (the enemy base: timers, the state
  object's execute at `*(*(actor+0x6b0))`, then 0x1290e30 for movement and collision; its course-collision query is
  0x12941e0 -> 0x1079e20 -> 0xe19390), spring 0x13b8430, P-switch 0x13e9040, carrier 0x13da5d0, claw 0x13e7b10,
  note-block bounce 0x1395510. Already decompiled: those, and 0x128a2d0, 0x128b250, 0x1295400.

## Method: port whole subsystems from the binary; do not patch a model (2026-11-14, evening)

The first day's work was driven by mismatches: write a model, compare with the dumps, read the game's code only
where a difference pointed, patch. That got each part to 99.9% of single updates and then stalled, because in a
chaotic system every unread corner costs whole trials, and a patch fitted to one case breaks another. The steps
that did land at once were the ones ported from the code operation for operation (the crush, the claw's swing, actor
tops, the ride step). Measured the same evening: of the functions the game enters inside the chamber actors'
updates, the notes and headers so much as named 38 of 84 in the collision query, 13 of 64 in the enemy base, 30 of
115 in the enemy states and collision object, 30 of 158 in the item, spring, carrier and claw code.

So the rule from here on:

- **The unit of work is a game function, and the measure is the inventory**, `functions.tsv` (`inventory.py`): every
  function entered inside a chamber actor's update, with a status. `ported`: its code has been read in full and
  every path it can take here is in the model (or listed as missing). `irrelevant`: it cannot change anything the
  model keeps (presentation, sound, effects), with the reason. `partial`, `unread`. A function is not `ported`
  because a checker passes.
- **No fits.** A rule comes from the function that implements it. "Seen in the dumps, not read" is a note about
  where to read next, never something the model relies on. Where a fit is in the model today, it is a bug to fix.
- **Read a function once, in full, and write it down** (the notes say what it takes, what it writes, every branch),
  then port it; don't read around a mismatch.
- A rule counts as `ported` only when it is in our model and the dumps agree.
- The checkers stay as the test: both builds (plain and `-ftrivial-auto-var-init=zero`), nothing made worse.
- Data that is not in an actor (the static collision grid, managers, tables) is read from a heap dump:
  `oracle.py <tag> --env LOCK_TRIAL_HEAPDUMP=<file> --env LOCK_TRIAL_HEAPDUMP_AT=<update> <one name>` and
  `tools/read_heapdump.py` (`runs/heap1_trace/heap_2400.bin` is the no-blocks trial after update 2,400, 3.3 GB).

## Priority: everything heavy runs in the background

The computer this runs on is usually somebody's working machine. On 2026-11-14 six search processes plus three checks
took the load average of an 11-core one to 50. So:

- Run anything that takes more than a few seconds under `/usr/sbin/taskpolicy -b nice -n 19 <command>`: checkers,
  benchmarks, scans of the dumps, compiles of large files, searches. `oracle.py`, `re/decomp303.sh`, `both.sh` and
  `bench.sh` do this themselves; a script or command you write yourself does not until you add it.
- One heavy job at a time per worker, and no more than two processes inside it. Look at `uptime` first: if the
  one-minute load is above about 12, wait or run a smaller job.
- Background priority makes things slower. That is the intended trade.
- **Waiting for a job: wait on its output, not on `pgrep -f`.** `until ! pgrep -f "some/path/prog"; do sleep 10; done`
  never ends, because `pgrep -f` matches the waiting shell's own command line, which contains the pattern (two such
  waiters sat for three and a half hours on 2026-11-15). Wait for a line the job prints at its end
  (`until grep -q END file`), or use `pgrep -x <name>`, and give every wait loop a time limit.

## What each part delivers (in this folder)

- `<part>.h`: C99, header-only, `static inline` functions on fixed-size structs, no allocation, no globals that are
  written, no library calls except `fmaf`, `sqrtf`, `fabsf` (tables the game uses go in as `static const` arrays).
  It must compile as C and as C++ (CUDA includes it).
- `<part>_check.c` (or `.py` driving a C build): **the one-step check.** For every update t in a `.mem` file: fill
  the part's struct from the dump at t, give it what it needs of the other actors from the dump, step once, compare
  every field it models with the dump at t + 1. Report how many updates are exact per file and print the first
  mismatches. Then the same free-running (the part's own state carried forward, the others still from the dump).
- `<part>.md`: the rules as found (states, constants, the fields and their offsets, the order things happen in an
  update, what is read from other actors and from which update), and what is not handled.

Aim: every update of all six reference files exact in the one-step check, and whole trials exact free-running.
Say plainly what is not reached. A rule you could not derive is better left as a flagged gap ("unknown: X happens
here") than guessed: the simulator can refuse such a trial and leave it to the game.

Built with `-O2 -ffp-contract=off`. Run scripts from the repo root with `python3 -I` or `.venv/bin/python -I`
(the venv has numpy and capstone). Nothing here is committed by a worker; game-derived files stay under `extracted/`.
