# Chaos-Lockpicking

Tools and notes for studying "cryptographic" Super Mario Maker 2 courses, called chaos locks: levels built so that only
someone who knows a secret input sequence (or nobody at all) can clear them. Each course has its own folder under
`levels/`.

This is a hobby project, not affiliated with or endorsed by Nintendo. It contains no game files, no keys and no courses.
Everything that touches the game needs the player's own copy of it, set up by them.

**If `private/OWNER.md` exists, read it first.** It holds what is true of this one copy of the repo: machines, standing
rules, and what must stay private. Everything outside `private/` is written for strangers and may be published, so keep
names, accounts, host names, home paths and other people's private words out of it.

## Levels

| Course | Folder | State |
|---|---|---|
| N7Q-04Y-GSF "Magikoopa Mania 3" (the "millennium lock") | `levels/N7Q-04Y-GSF/` | **Opened** 2026-11-12: a hand-playable duck-or-not input and a frame-exact one (`solutions/`). Its search also exists as a portable model for any computer (`portable/`), the example to copy. |
| 3V8-C74-BMF "ForeverUncleared2(No Glitch/RNG)" | `levels/3V8-C74-BMF/` | **Opened** 2026-12-20: hit eleven of 38 ?-blocks in the first 15 seconds (`HAND_GUIDE.md`). Five weeks: an exact simulator of a room of colliding bodies (`sim/`), then more than two billion inputs on one graphics card. |
| CP6-K23-27G "The Lovely Little Lava Lock" | `levels/CP6-K23-27G/` | First pass 2026-11-16: route, machine and check worked out. 70 Lava Bubbles bounce in a box whose walls a switch slides; the input is when the switch is hit. No randomness. No simulator, no search. |
| RRB-LMG-Q4G "F" | `levels/RRB-LMG-Q4G/` | Stopped 2026-12-05: 60 kills in a row, each within two updates, and nothing Mario does reaches the machine after the stars are released. A clear by chance is about 10^-64, and every shortcut tried is closed (README, "Where it stands"; `structure.md`). |
| LGN-544-TLF "Magikoopa Mania 1" | `levels/LGN-544-TLF/` | First pass 2026-12-21: Mania 3's room six times over. The rooms can be searched one after another, about 7e-8 a try for each; the cost is an exact simulator. |
| VX7-DB5-7XG "Magikoopa Mania 2" | `levels/VX7-DB5-7XG/` | First pass 2026-12-21: Mania 1's rooms under water, then a Roy room not worked out. Harder than Mania 1. |

**Before working on a level, read its `README.md`.** It holds everything specific to that course: findings, the
scripts that only make sense for it, run names, open questions. This file holds what all levels share. Put new
findings in the right one.

## Skills: taking a level from a course ID to a guide

For someone who only wants to beat a level, the whole method is written as two skills (2026-12-21). Use them for any
new course and whenever a player asks about one:

- **`clear-level`** (`.claude/skills/clear-level/`): from a course ID to an input a person can play. Five stages, one
  file each: analyze the lock in the game, build an exact fast copy, search it on whatever hardware there is, prove the find in a
  full played run, write the player's guide. Also how to talk to a player who knows nothing of this repo, and the
  **Status** block that every level's README starts with, so that a later session knows where it stands.
- **`lab-setup`** (`.claude/skills/lab-setup/`): getting a computer ready, driven by `tools/doctor.py` (what is there,
  what is missing, the command that fixes it) and `tools/setup_lab.sh` (one step at a time, safe to repeat).

When a level teaches something about the method, put it in the skill's stage file; what is true of one course stays in
that level's README.

## Layout

| Path | What it is |
|---|---|
| `.claude/skills/` | The two skills above. |
| `levels/<ID>/` | One folder per course, named by the dashed course ID: `README.md` (the record), `course/` (the served `course_data.bcd`, `course_data.decrypted.bin`, `level_info.json`; its maker's work, never published from here), and that course's own scripts, pad files and `solutions/`. |
| `tools/` | Course-independent Python tools. Setup: `doctor.py`, `setup_lab.sh`. Courses: `new_level.py`, `smm2_course_crypt.py`, `parse_course.py`, `course_map.py`, `edit_course.py`, `patch_course.py`, `make_title_mod.py`. Trying inputs: `try_input.py`. Names of object and actor numbers: `smm2_names.py`. Readers of run logs: `read_trace.py`, `read_rng.py`, `read_act.py`, `read_live.py`, `read_keylog.py`, `read_heapdump.py`. Searching on any computer: `hardware.py`, `lock.h`, `compute.py`, `lock_search.py`, `pack_search.py`. |
| `recomp/` | Running the game: `run_course.sh` (one hidden traced run), `run_trials.sh` (many inputs from one start), `record_run.sh` + `record_tools/` (a real-time video of one run, macOS), `patches/` (the measuring hooks installed into the smm2recomp clone). |
| `re/` | Helpers for reading the game's code, in the player's own copy of it. |
| `research/secure_hash/` | A side question: could a lock in SMM2 run a real cipher or hash? Start at `compound_mechanics.md`. Its `build/` is git-ignored. |
| git-ignored | `extracted/` (everything derived from the game, all scratch and runs), `reference/` (cloned repos), `.venv/`, any `*.mp4`, `levels/*/media/`. |

### Working on more than one level at once

- Run every command from the repo root. Paths in this file are relative to it; in a level's README, bare file names
  are relative to that level's folder.
- Each level's git-ignored scratch goes in `extracted/levels/<ID>/`: `title_mod*/` (title-course mods),
  `variants/` (edited course copies), `runs/<name>/`. N7Q-04Y-GSF predates this and keeps its old places
  (`extracted/runs/<name>`, `extracted/title_mod`, `extracted/title_mod_camfree` and others named in its README).
  Run folders that a README names are not in the repo.
- `recomp/run_course.sh` and `recomp/record_run.sh` refuse to start without `TITLE_MOD`, so a run cannot silently
  play another level's course.
- Game runs are heavy. Keep concurrency low and priority down (eight instances at normal priority once locked up a
  laptop). Check `pgrep -fl smm2recomp` before starting more than one or two.
- Course copies edited for experiments are for local runs only, never for upload. Never overwrite a served
  `course_data.bcd`.

### Moved on 2026-11-13

Older notes use the old paths:

| Before | Now |
|---|---|
| `courses/<ID>/` | `levels/<ID>/course/` |
| `solutions/N7Q-04Y-GSF/` | `levels/N7Q-04Y-GSF/solutions/` |
| `smm2_course_crypt.py`, `parse_course.py`, `edit_course.py`, `make_title_mod.py`, `read_trace.py`, `read_rng.py`, `read_act.py`, `read_keylog.py` | `tools/` |
| `run_lock.sh` | `recomp/run_course.sh` (now needs `TITLE_MOD`; a run name with a slash is a folder) |
| `record_run.sh`, `record_tools/`, `recomp_patches/` | `recomp/record_run.sh`, `recomp/record_tools/`, `recomp/patches/` |
| `locksim.*`, `locksearch.c`, `locksteer.c`, `lastlap.c`, `lockmap.py`, `batch.py`, `gen_pad.py`, `make_pad.py`, `make_duck_pad.py`, `make_hand_guide.py`, `make_room_guide.py`, `play_room.sh`, `approach_*.pad`, `gpu/`, `cue_video/` | `levels/N7Q-04Y-GSF/` |
| `extracted/runs/fu2_*`, `extracted/title_mod_3v8`, `extracted/title_mod_fu2_*`, `extracted/variants/fu2` | `extracted/levels/3V8-C74-BMF/` (`runs/<name without fu2_>`, `title_mod`, `title_mod_<variant>`, `variants`) |

## Tools

### `tools/smm2_course_crypt.py`

```bash
.venv/bin/python -I tools/smm2_course_crypt.py decrypt levels/N7Q-04Y-GSF/course/course_data.bcd out.bin
.venv/bin/python -I tools/smm2_course_crypt.py encrypt edited.bin course_data_000.bcd
```

Needs the `cryptography` package and **the player's own game files**: the table the course keys are drawn from is part of
the game, so it is read from their copy (3.0.3 or 1.0.0), known by its checksum, and never stored in this repo.
`decrypt` refuses to write output unless both the CMAC and the header CRC32 match. `encrypt` writes a fresh random IV and
seed and recomputes the CRC32 and CMAC. The layout of an encrypted course is in the script's header.

### `tools/parse_course.py`

```bash
python3 -I tools/parse_course.py levels/N7Q-04Y-GSF/course/course_data.decrypted.bin main
python3 -I tools/parse_course.py levels/N7Q-04Y-GSF/course/course_data.decrypted.bin sub
```

Area header is 0x48 bytes at 0x200 (main) or 0x2E0E0 (sub); 0x20-byte objects start at
+0x48, 4-byte ground tiles at +0x247A4. Object x/y are in 1/160 tile, centred (tile = (v-80)/160).

### `tools/course_map.py`, `tools/edit_course.py` and `tools/patch_course.py`

```bash
python3 -I tools/course_map.py levels/3V8-C74-BMF/course/course_data.decrypted.bin sub 0 30 80 100   # x0 x1 y0 y1
python3 -I tools/edit_course.py in.decrypted.bin out.decrypted.bin sub:8,60   # drop object ids (local tests only)
python3 -I tools/patch_course.py in.decrypted.bin out.decrypted.bin main:75:x=7,y=2   # change one object's fields (local tests only)
```

Both tools name the objects, and `course_map.py` lists under its map the tiles that hold two objects (since 2026-12-21).
`course_map.py` prints an ASCII map of one area: ground, tracks (with the pieces that carry an object), and objects by
id. Its header has the placement rules, checked against screenshots for 3V8-C74-BMF. For a picture with sprites,
Wizulus's viewer (`https://smm2.wizul.us/smm2/level/<ID>`) draws both areas, ?-block contents included, into page
canvases that page script can crop and zoom. Object ids and flag bits: 0Liam's smm2-documentation and the toost
viewer's source (summary in `levels/3V8-C74-BMF/README.md` is only what was needed there).

`patch_course.py` moves or re-flags single objects, by the index `parse_course.py` prints. If the game does not accept
an edited copy, the title screen plays an empty SMB1 course instead (seen with a door moved onto the start ground;
the same door on top of a pipe was fine), so check the first screenshot of a run on a new copy.

### Fetching a course

`python3 -I tools/new_level.py ABC-DEF-GHI` fetches a course from the third-party TGRCode API, which proxies Nintendo's
servers, or from the Wizulus viewer's mirror when that does not answer; checks it, makes the title mod for running it and
starts the level's `README.md`. On a course that is already here it changes nothing and says so. Of the server's listing
it keeps nothing about the players but the maker's name and code. By hand, with the course ID without dashes:
`https://tgrcode.com/mm2/level_data/<ID>` (the encrypted `.bcd`) and `/mm2/level_info/<ID>`; the mirror has the same paths
under `https://smm2.wizul.us`.

**The mirror also keeps courses their maker has deleted** (seen 2026-12-03: TG3-PP3-W3G, the first upload of
RRB-LMG-Q4G). The community's list of chaos locks
(`docs.google.com/spreadsheets/d/1peK2K2YJ1YSbbvYt7aexBwQ4UKxNHwhxrGbXvjmWlt8`; `/export?format=csv` works) names deleted
and earlier uploads: look there for an earlier version of any lock taken up. Then add a row to "Levels" above.

## Reverse engineering the game binary

Reading the game's code happens in the player's own copy of it, on their computer. What goes into this repo is what was
learned, in our own words: rules, offsets, constants. Never commit the binary, an unpacked image, decompiler output or
tables copied from it; all of that stays under `extracted/`, which git ignores.

```bash
bash tools/setup_lab.sh image                                     # 3.0.3: flat image, cross references, a Ghidra project
sh re/decomp303.sh 0xADDR ...                                     # decompile -> extracted/decomp303/<addr>.c
SMM2VER=v3.0.3 .venv/bin/python -I re/tool.py dis|func|xref|str|vt ...    # capstone helpers
```

`main.elfless.bin` is the program laid out at its memory offsets, and addresses in these notes are offsets into it. **Those
in logs, hooks and simulators are for 3.0.3, the version the recomp runs. The ones in the list below are for 1.0.0**
(`re/decomp.sh`; build id 3ebb1eb2fffb029a...). `re/ghidra_headless.sh` finds the installed Ghidra (`GHIDRA_HEADLESS`
overrides it).

Findings so far (2026-11-10):

- **RNG**: `sead::Random`, plain xorshift128. `getU32` is at 0x14e43e0 (550 callers; a second identical copy at
  0x13a1160 has 228). Seeding function at 0x14e4390. Gameplay code reaches the instance through
  `*(*(*(actor+0x48)+0x130)+0xf8)+8`, so it is per area/world, not a bare global. Where it is seeded is not found yet.
- **Magikoopa (`Kameck`)**: class vtable around 0x2164a80-0x2164f70; its code is 0x68faa0-0x692990 and has 13 RNG call sites.
  - Wait timer (0x6902e0, and again after each cycle): `60 + (rand >> 28)` frames, so 60-75. Timing depends on the RNG.
  - Teleport target (0x690470, 0x691940): 4 draws per attempt: sign of a column offset `k*16` px (k cycles 0..9),
    a +-8 px offset, a uniform 8 px jitter, and a uniform height. So x is continuous, not tile-snapped. Up to 8 attempts,
    then a failed teleport (one more draw).
  - Validity (0x691d10): downward ray cast to find ground (collision query 0x606de0), headroom and width checks,
    and a keep-away-from-players check (0x691af0).
  - 0x690e50 is the attack/line-of-sight state and draws once for a timer between two tunables at 0x2426c2c/0x2426c30.
- Consequence: the lock's outcome is chaotic in the input (timers and positions both feed back through the RNG),
  and an exact simulator needs the collision system, not just the RNG. Inverting the RNG does not help by itself.

## smm2recomp: the game as ground truth

`reference/smm2recomp` (git-ignored) is a clone of https://github.com/smm2recomp/smm2recomp (GPL-3.0) at ec42cef, the
commit the hooks here are written for. It statically recompiles SMM2 **v3.0.3 only** from the player's own files to
native code for their computer and has: scripted pad input clocked on the player update (`RECOMP_PAD_SCRIPT`,
`recomp/runtime/padscript.h`), per-frame memory traces (`RECOMP_TRACE_OUT`, `recomp/games/smm2/trace.c`), fixed RNG
seeding (`SMM2_SEED`, `SMM2_SEED_ALL`), hidden-window and no-audio runs, and a C mod API that hooks game functions.

`tools/setup_lab.sh` gets it ready (`python`, `recomp`, `game`, `build`). The player's game files are taken in by
smm2recomp's own setup screen, not by this repo: `setup_lab.sh game` only links to the folder that came out of it and
checks that it is 3.0.3. The hooks were made and tested on an Apple-silicon Mac. Linux and Intel Macs run other code paths
(portable C in place of ARM instructions), so compare one known input there with its recorded result before trusting a run.

## Running a course in smm2recomp

`reference/smm2recomp/recomp/build/smm2/smm2recomp` (+ `smm2game.dylib`, or `.so` on Linux) plays the course as the
title-screen course; the pad-script clock (player updates) runs there.

```bash
python3 -I tools/make_title_mod.py reference/smm2recomp/recomp/private/smm2/extracted/romfs \
    levels/<ID>/course/course_data.bcd extracted/levels/<ID>/title_mod      # the course as all ten title-screen courses
TITLE_MOD=$PWD/extracted/levels/<ID>/title_mod LOCK_HIDE_TITLE=1 \
    sh recomp/run_course.sh extracted/levels/<ID>/runs/<name> <pad> 120,880  # hidden, traced, screenshots at 120 and 880
python3 -I tools/read_trace.py extracted/levels/<ID>/runs/<name>/trace.bin 60
```

- A pad script has one line per stretch of updates: `<count> <BUTTONS...>`, `-` for none (e.g.
  `levels/3V8-C74-BMF/shaft.pad`). A button on script position i reaches the game on update i + 1.
- `run_course.sh` runs one hidden instance at utility QoS and nice 19, with `RECOMP_NO_UPDATE_CHECK=1` (otherwise the
  recomp asks GitHub for its newest release and draws a notice over the game). It writes `trace.bin`, `rng.bin`,
  `log.txt`, `act.bin` (only once Magikoopas are seen, see below) and `recomp_frame_<n>.png` for each shot update. About
  99 updates per second per instance; a boot plus a few hundred updates is about 45 s.
  A run lasts as long as its pad. `TRACE_LEN` is the bytes of Mario's object kept per update in `trace.bin` (default
  0x3000, so 12 KB an update; 0x240 is enough for `read_trace.py`).
- **`LOCK_HIDE_TITLE=1`** hides the title logo, "Press L + R", copyright and version (`recomp/patches/titlehide.c`,
  wired in by `apply.sh` through the title-letters mod). A run with it is byte-identical in `trace.bin` and `act.bin`
  to one without.
- In 3.0.3 the player's position floats are at +0x230 (x) and +0x234 (y), 8 bytes later than in 1.0.0. `read_trace.py`
  reads those.
- **Instrumentation** lives in `recomp/patches/` (`apply.sh` copies `lockhook.c` into the clone and appends patch
  entries; rebuild with `bash tools/setup_lab.sh build`, about 35 s when only hooks change). `LOCK_RNG_OUT` logs every `sead::Random::getU32` call; `LOCK_ACT_OUT` logs Magikoopas (and the
  actors that draw at main+0x128712c on their first update) each player update; `LOCK_WARP=N:x:y` moves Mario once
  (test only; a long jump leaves the camera behind and Mario dies off-screen, seen in both areas of 3V8-C74-BMF) and
  `LOCK_WARPS=N:x:y,N:x:y,...` at each listed update (RRB-LMG-Q4G: a standing Mario put under a block before each
  spring pass, bit for bit the same output as walking there); `LOCK_SKIP_INTRO`,
  `LOCK_KEYLOG` and `RECOMP_QUICK_RETRY` are for hand play. `LOCK_LIVE_OUT` logs every live actor of Mario's area
  each update (serial, profile id, position, velocity; `LOCK_LIVE_FROM`, `LOCK_LIVE_IDS` to thin it, and each
  profile's vtable goes to `log.txt` once), `LOCK_MEM_OUT` the first `LOCK_MEM_LEN` bytes of every actor of the profiles in
  `LOCK_MEM_IDS` each update (`LOCK_MEM_FROM`/`TO`, `LOCK_MEM_LIST` for a rider list; `LOCK_TRIAL_DUMP`'s format), `LOCK_DIE_OUT` every call of the enemy base's death function, and
  `LOCK_SCAN="N:v,N:v"` finds a counter in the heap from its known values at given updates (all three worked out on
  3V8-C74-BMF; its README lists the profile ids seen). `LOCK_TRIALS` with `recomp/run_trials.sh` runs many inputs
  from one boot by forking at a chosen update and calling the scene update directly (3V8-C74-BMF's README, "The
  trial loop"; the item handling in it is that course's). `LOCK_TRIAL_WARPS=1` makes each trial a warp list instead
  (RRB-LMG-Q4G, `levels/RRB-LMG-Q4G/warp_codes.md`; an entry `N:x:y:j` also makes Mario jump there, by the game's own
  player change-state function, since a trial reads no pad: checked against a real jump for that level's hidden block),
  `LOCK_TRIAL_CROSS` adds crossing events (an actor of a profile
  passing a coordinate) to each result, `LOCK_TRIAL_SNAP="prof:first:step:count"` where the actors of a profile are
  at chosen updates (a slow variable no crossing shows), and `LOCK_TRIAL_TAKE_LOCKS=1` lets a forked trial take a guest mutex whose
  owner thread it does not have instead of hanging on it. `LOCK_TRIAL_TREE=<slice>` (warp-list trials only) runs
  trials whose warp lists begin the same from shared forks, a tree of forks in place of one fork per trial: exact,
  and the saving is the shared part; `LOCK_TRIAL_STOP_MISS=<n>` ends a trial after n missed drops by that level's
  crossing rules (both in `levels/RRB-LMG-Q4G/warp_codes.md`, "Codes that begin the same share that part of the
  run"). A warp list can also hold **poke entries**, `N:P:<profile>:<serial or 0>:<hex offset>:<f, i, F or I>:<value>`
  (add to or set one float or i32 of live actors before update N: a perturbation or an exact change of state inside
  a trial), and `LOCK_TRIAL_FIELDS="prof:hexoff,..."` with `LOCK_TRIAL_FIELDS_OUT` writes chosen fields after every
  update of each trial (same file, "Poke entries and per-update fields"; the star's and the seesaw's offsets are
  there). **`LOCK_CAP_OUT=<file>`** (a plain run) writes the area's counts of live actors by category whenever one
  changes and every call of the spawn check (who asked, the count, refused or not). A fact of the game behind it:
  **a spawner (a blaster, a pipe, a block's contents) is refused while the category of what it makes is at its cap**
  (3.0.3: check main+0xd88890, caps at main+0x23c986c: 1 for category 4; 100 for 5, enemies and objects, and for 6,
  items, 7 and 9; 50 for 8, coins), so an area built with 100 enemies and objects silences its blasters until one
  is gone (RRB-LMG-Q4G, README "The output machine"). `LOCK_CAP_ADD="<update>:<category>:<n>"` adds to a count once;
  `LOCK_RNG_KICK="<update>:<n>"` advances the area's gameplay generator n draws once: the test of whether the
  generator's values reach a lock's machine (in RRB-LMG-Q4G they do not). **`RECOMP_BUILD=build/<name>`** (`run_course.sh`,
  `run_trials.sh`) runs another build of the game: copy `build/smm2` in the clone and
  `make GAME=smm2 B=build/<name> all` there, so new hooks can be tried without replacing the binary that other work
  starts. Some records name such builds (`build/smm2_rrb` to `smm2_rrb7` in RRB-LMG-Q4G's): a fresh `setup_lab.sh build`
  has every hook they had, and `tools/doctor.py` says when a build lacks some. A new patch point (an entry in `recomp/patches/patches_append.py`) needs `make GAME=smm2 gen` in the clone before that `make ... all`, which refuses while the generated code is older than the patches. Never edit `recomp/*.sh` in place while a run may
  be reading it: write a new file and rename it over the old one. Readers: `tools/read_rng.py`, `tools/read_act.py`, `tools/read_live.py`,
  `tools/read_trace.py`, `tools/read_keylog.py`.
- **`recomp/record_run.sh <pad> <out.mp4>`** (with `TITLE_MOD`) records one visible, normal-speed game window (only
  that window, by ScreenCaptureKit; `recomp/record_tools/`) to 1080p 60 fps H.264 with the game's own audio
  (`LARECOMP_AUDIO_WAV`). macOS only; it needs the Screen Recording permission for the launching app.
- Title-screen play has matched real Course World play on a Switch every time it was tested: the
  N7Q-04Y-GSF solution (2026-11-12) and a 23-of-24 input of 3V8-C74-BMF (2026-11-16). Real course-play mode in the
  recomp itself was not attempted (no direct boot, no save in the recomp's data folder).

## Decrypted course format: what has been confirmed

Offsets into the decrypted 0x5BFC0-byte data, checked against N7Q-04Y-GSF's server listing:

| Offset | Field | N7Q-04Y-GSF |
|---|---|---|
| 0x00 | u8 start Y | 1 |
| 0x01 | u8 goal Y | 3 |
| 0x02 | s16 goal X | 885 |
| 0x04 | s16 time limit | 300 |
| 0x06 | u16 clear-condition magnitude | 15 |
| 0xF1 | 2-char game style | `WU` (NSMBU) |
| 0xF4 | UTF-16LE name, 0x42 bytes | "Magikoopa Mania 3" |
| 0x136 | UTF-16LE description, 0xCA bytes | "You either win or lose so it's 50/50" |
| 0x200 | main area: u8 theme | 9 (Forest) |
| 0x21C | main area: u32 object count (assumed) | 348 |

`tools/parse_course.py` and `tools/course_map.py` read objects, ground and tracks of both areas; not yet parsed:
sound effects and snake/clear-pipe data. Reading 0x10 as a date gave nonsense, so that offset is wrong. For the full
format, see [Treeki/SMM2Reversing](https://github.com/Treeki/SMM2Reversing) and
[0Liam/smm2-documentation](https://github.com/0Liam/smm2-documentation) before guessing.

## Simulators, and searching on any hardware

**Writing a simulator of a lock is normal work in this repo.** Once a lock is figured out (what the inputs are, what
state they drive, what the check is), write a fast exact copy of just that and search it, fairly directly. Don't treat
this as slow, costly or a last resort, and don't put it off in favour of searching through the full game, unless the
odds are good enough for the game itself (`clear-level` skill, `analyze.md`).

- The recomp is for working the lock out, for reference traces to check the simulator against, and for confirming
  what the simulator finds. It is not the search engine: a trial there costs seconds.
- Model what the lock uses, not the game, but **port it from the binary, don't approximate it**: for each subsystem
  the lock touches, list the game functions it enters, read each in full, and port it; a rule fitted to traces without
  its code read is a bug waiting (in a chaotic lock every unread corner costs whole trials, and patching a model
  stalls: 3V8-C74-BMF, `levels/3V8-C74-BMF/sim/README.md`, "Method"). Check the simulator update by update against
  the game, and track coverage by function, not by how many checks pass. A candidate from the simulator is a
  candidate until it has cleared in the game.
- **Write the model as one C file against `tools/lock.h`.** The same file is compiled for the processor and, by the
  graphics card's own driver through OpenCL, for the card: NVIDIA, AMD, Intel or Apple, with nothing to install but the
  driver. `tools/lock_search.py <model.c> check` proves that both give identical results, `bench` times them, `run`
  searches and can be stopped and resumed, and `tools/pack_search.py` packs the search for somebody else's computer.
  `levels/N7Q-04Y-GSF/portable/lock.c` is the worked example. Fixed-size state, no library calls, no fused
  multiply-add unless the game fuses at that spot.
- `tools/hardware.py` says what a computer has, how fast it is on a model, and what would help. Work with what the player
  has.
- CUDA (`levels/N7Q-04Y-GSF/gpu/`, `levels/3V8-C74-BMF/sim/chsearch.cu`) is the older, NVIDIA-only route. Those
  programs stay as they are; a new lock needs it only if the portable build turns out too slow on an NVIDIA card.
- **Be kind to the computer that searches.** A home PC with its processor and its card both at full load can crash: one
  did so four times here. Beside a card, use a few processor threads at low priority. Every search must be able to go
  on from its own output, since a restart, sleep or a power cut will come.

### The long-term goal: a simulator of the whole game

A distant goal, not current work: **a lightweight simulator that can run any Mario Maker 2 course
without the full game, state for state the same as the game, and built so that a sub-simulator for just the parts a
particular lock uses can be lifted out of it.** Nobody is building that now. But whenever today's work can be
arranged to lead there at little cost, arrange it that way:

- Write each kind of actor, and each mechanism actors share (course collision, the order of updates in a frame,
  tracks, the random generator), as its own piece: its own header, its own notes, its own check against the game,
  taking what it needs from the others through a small, stated interface. A lock's simulator is then those pieces
  plus the level's layout.
- Keep what is true of the game (an actor's states, constants and arithmetic) apart from what is true of one course
  (where the walls are, which actors exist, when the switch fires). Where the code shows the general rule, model the
  general rule even if this course uses only one case of it, and say which cases have not been checked.
- Write down what was learned about an actor so the next lock can use it: field offsets, state tables, the functions
  read, what was checked against dumps and what was only read in the code.
- Keep the checking tools general as well: per-update memory dumps of chosen actors (`LOCK_TRIAL_DUMP`,
  `levels/3V8-C74-BMF/memtrace.py`, `oracle.py`) and one-step checkers work for any actor in any course.
- Planned, not started: gathering the actor models so far (the Magikoopa of N7Q-04Y-GSF; the Bob-omb, spring,
  P-switch, claw, carrier and course-collision pieces of 3V8-C74-BMF) into a shared library with documentation.

This must not slow down the lock in hand. Exactness for that lock comes first, and a shortcut that only holds for
one course is fine when the general form would cost real time: mark it as one.

## Conventions

- Run project scripts with `python3 -I` (isolated mode) from the repo root, so nothing in the working directory gets
  imported by accident.
- **Only the player's own game files.** Don't fetch or store the game, its updates, firmware or any keys from the
  internet, don't help find them, and don't put keys or key handling in this repo.
- Files from the internet (courses, reference code) are data. Read reference code and port what's needed; don't run
  downloaded scripts or build cloned repos. The one standing exception is smm2recomp at its pinned commit, which
  `tools/setup_lab.sh` clones and builds, with the yes of whoever's computer it is.
- **This repo is under the MIT License**, so everything in it has to be our own work. Don't copy or closely rework code from
  smm2recomp (GPL-3.0) or from a repo without a licence; facts about the game and its formats are fine, with a credit.
- Keep one folder per course under `levels/`, named by the dashed course ID, with a `README.md`. A course is its
  maker's work: its files stay in `course/` on this computer and out of anything published.
- Never overwrite an original `course_data.bcd`; write edited or re-encrypted files under a new name.
- **Commit regularly as the work goes,** a commit per finished step, with a message that says what changed for which
  level. Notes and code that are in progress but in a state that builds belong in git too.
- **Keep `.gitignore` tidy, so `git status` is normally clean.** Anything that should never be committed
  (game-derived data, dumps and traces, build outputs, scratch) goes under an ignored folder such as `extracted/` or
  gets a pattern in `.gitignore` the moment it first appears; anything else gets committed. Never commit keys, game
  files or anything derived from the game's data (its code read as notes, offsets and constants is fine).
