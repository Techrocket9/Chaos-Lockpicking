# Stage 0 findings

2026-11-11. Stage 0 of `simulator_plan.md`: groundwork. Sections 1 to 6 come from reading the v3.0.3 and v1.0.0 code
images and local files, with no game runs. Section 7 is one game run made afterwards.
Nothing was installed into the smm2recomp clone, and nothing outside `research/secure_hash/` was changed.

## Headline

**The global ON/OFF bit is rate-limited by the game: at most one toggle every 15 updates, and hits that arrive in
between are thrown away.** A hit does not flip the state; it sets a request flag that the frame update applies once.
So two hits on the same update count as one, and the bit can change at most 2,000 times in a 500-second level.

This rules out the machine `design_notes.md` ranked first (a bit-serial cipher that spends a toggle on every XOR and
AND). The smallest real cipher needs about 9,900 toggles. `design_notes.md` section 5.2a has the revised numbers.

**Confirmed in the game the same day** (run `toggle1`, section 7): 20 timed hits, 22 screenshots, every one as the
code predicts. Hits 15 or more updates after the last toggle flip the blocks; hits 14, 12, 10 and 8 updates after it
do nothing.

## 1. The switch-state object (v3.0.3)

A single object holds the P-switch and ON/OFF state. Its pointer is at **main+0x2bf8d58** (it and main+0x2bf8d50 are
cleared together by the destructor at main+0x13eb220, the usual shape of a sead singleton).

| Offset | Size | Meaning | Evidence |
|---|---|---|---|
| +0x20 | u32 | P-switch timer, counts down each update while active | set to 0x21c = 540 at main+0x16c4a48; decremented at main+0x16c5084 |
| +0x24 | u32 | a second timer that also has to reach zero before P ends | read at main+0x16c50d4, written at 0x16c52a8; purpose not worked out |
| +0x28 | u8 | P active | set to 1 at main+0x16c4a44, cleared at 0x16c52b8; read at 27 sites |
| +0x29 | u8 | P press requested | set by the one-instruction function at main+0x13d7300; consumed at 0x16c4a38 |
| +0x2a | u8 | **ON/OFF state, 1 = ON** | initialised to 1 (the word 0x10000 stored at +0x28, main+0x16d42a4); read at 41 sites; toggled only at main+0x16c4b40 |
| +0x2b | u8 | **ON/OFF toggle requested** | set at main+0xe4fdbc, in the block-hit handler that starts at main+0xe4f830, when the hit block's type byte is 0x0a |
| +0x2c | u8 | **ON/OFF cooldown** | set to 15 on a toggle; decremented each update |

The code that applies requests is in the per-update scene function that starts at main+0x16c2c70 (a very large
function; Ghidra's decompiler times out on it, so this is read from disassembly):

```
16c4a38  ldrb w8,[x21,#0x29]      ; P press requested?
16c4a3c  cbz  w8, ...
16c4a40  mov  w8,#1
16c4a44  strh w8,[x21,#0x28]      ; P active = 1, request = 0
16c4a48  mov  w8,#0x21c
16c4a4c  str  w8,[x21,#0x20]      ; P timer = 540 (a press while active restarts it)
   ...                             ; notify listeners
16c4b18  ldrb w8,[x21,#0x2c]      ; cooldown
16c4b1c  cbz  w8, 16c4b28
16c4b20  sub  w8,w8,#1
16c4b24  strb w8,[x21,#0x2c]      ; cooldown -= 1
16c4b28  ldrb w9,[x21,#0x2b]      ; toggle requested?
16c4b2c  cbz  w9, 16c5074         ; no: skip
16c4b30  tst  w8,#0xff            ; cooldown still running?
16c4b34  strb wzr,[x21,#0x2b]     ; the request is cleared either way
16c4b38  b.ne 16c5074             ; yes: the request is dropped
16c4b3c  ldrb w8,[x21,#0x2a]
16c4b40  eor  w8,w8,#1
16c4b44  strb w8,[x21,#0x2a]      ; ON/OFF ^= 1
16c4b48  mov  w8,#0xf
16c4b4c  strb w8,[x21,#0x2c]      ; cooldown = 15
   ...
16c5074  ldrb w8,[x21,#0x28]      ; P active?
16c507c  ldr  w8,[x21,#0x20]
16c5084  sub  w10,w8,#1           ; P timer -= 1 (something happens when it reaches 0x78 = 120)
```

What follows from it:

- **One toggle per update at most.** The request is a flag, not a count.
- **15-update cooldown.** After a toggle on update t, requests seen on updates t+1 to t+14 are discarded (not
  deferred); a request seen on t+15 toggles again.
- **One state for the whole course.** There is one object and one byte. Nothing in it is per area.
- **Readers read the byte directly** (41 sites), so everything that depends on ON/OFF sees the same value once it has
  changed. Whether a hit made by an actor on update t is applied on t or t+1 depends on where the scene function runs
  relative to actor updates; not established.
- **P switch: 540 updates**, restarted by a press while active. This confirms the figure in the clone's Rust code.
- No other writer of the ON/OFF byte was found, so there is no path around the cooldown.

Not yet established: the same logic in other game styles (it is one code path, so presumably yes), and behaviour in
v1.0.0 (not needed: courses run on the current version).

## 2. The clone's cited addresses are a mix of versions

`survey.md` and `simulator_plan.md` quote addresses from the clone's Rust comments. Checked here: they are offsets
into `main` plus 0x7100000000, but **some are v1.0.0 offsets and some v3.0.3**. The switch-state timer
(0x71016c4a48) is v3.0.3. The spawn, despawn, cull and track-junction addresses are v1.0.0.

`tools/match_fn.py` maps a function from one version to the other by its instruction skeleton (checked on
`sead::Random::getU32`: v1.0.0 0x14e43e0 maps to both known v3.0.3 copies, 0x186240 and 0x29a150).

| What (per the clone's comments) | v1.0.0 | v3.0.3 |
|---|---|---|
| Despawn check | 0x2d30 | **0x8d98c0** (36 call sites; field offsets shifted by 8, e.g. +0x338 becomes +0x340) |
| Cull box | 0x792c90 | **0x1294a80** |
| Spawn zone | 0x3fbbc0 | **0xe3f9a0** |
| Spawn of course actors | 0x3fcb90 | no skeleton match; not found yet |
| Track junction reading ON/OFF | 0x341a00 | no skeleton match; not found yet |
| Enter "die" state | 0x795220 | no skeleton match |
| Editor placement check | 0x57f940 | no skeleton match |

The matches are by code shape only. What each function does has not been re-derived here.

## 3. Course reader and writer

`tools/course.py` reads and writes decrypted course data (header, both areas, objects, ground, tracks; other arrays
kept verbatim). Self-test: **181 courses (N7Q-04Y-GSF and the 180 built-in courses from the extracted romfs), 32,007
objects, byte-identical after a load and save**, with every object and track record rebuilt from its fields.

`tools/corpus.py` shows how the built-in courses store any part (flags, child parts, sizes), as a guide to legal
records. For example the two colours of dotted-line block are flags 0x06000040 (542 uses) and 0x06000044 (577 uses).

## 4. Micro-course generator

`tools/microcourse.py` builds a course from nothing: N7Q-04Y-GSF's header as the template (it is known to load
through the title-screen mod), all parts removed, areas resized, then parts placed by tile. It refuses the start zone
and goal ground, checks the editor's per-area part limits (as given in the clone's `rules.rs`), encrypts with this
repo's `smm2_course_crypt.py`, and writes an ASCII map, a pad script and a list of screenshot updates.

First course, `toggle1`: Mario walks into a one-tile-high dead end under an ON/OFF switch and jumps at intervals from
40 down to 8 updates, with a dotted-line block of each colour in view. If the reading in section 1 is right, jumps
closer than 15 updates apart will not all toggle the blocks. The repo's existing decryptor accepts the generated
`.bcd` (CMAC and CRC32 pass), and the game loads and plays it (section 7).

`tools/run_micro.sh toggle1` runs it (one hidden instance, low priority, its own title-mod folder, output under
`build/runs/`). It refuses to start if another recomp instance is running.

## 5. Logging hook (draft)

`recomp_hook/simhook.c`, `patches_append.py`, `apply.sh`, and the reader `tools/read_sim.py`. One record per player
update: the switch-state fields above, the player's position, and every actor that entered the despawn check
(main+0x8d98c0) since the last record, in first-call order, with its vtable and position. The C file passes a syntax
check against the clone's headers. **It is not installed.** Installing it changes files in the shared clone and needs
a rebuild, so it waits for a go-ahead and for the other session to be idle. `toggle1` can be read from screenshots
without it.

Open: whether the despawn check sees every actor class a design would use, and whether its call order is the actors'
update order.

## 6. Starting a course in normal play

Not solved. The clone offers two routes, both more work than the title-screen mod: its own course server (`mmk
server` with a folder of courses, then Course World in the game), which means building the clone's Rust code; or
placing the course in a Coursebot slot of the save and driving the menus with the clone's test-input channel
(`RECOMP_EDIT_CTL`). Whether title-screen play differs from course play remains open (`AGENTS.md`).

## 7. The confirming run (`toggle1`, 2026-11-11)

One hidden recomp instance at utility QoS and nice 19, about 35 seconds; no other instance
was running. No hook was installed; the result is read from screenshots (`tools/shot_state.py`) and the standard
trace. Output is in `build/runs/toggle1/` (git-ignored).

- **The generated course loads and plays** on the title screen without the corrupt-course bypass. Mario walks from
  x = 72 px to the dead end at x = 152.1 px (update 68) and stands under the switch.
- **A jump with no headroom is a hit.** Each one-update press of A lifts Mario 0.1 px for one update (the update
  after the press) and hits the switch.
- **Block colours.** A dotted-line block with default flags (0x06000040) is the blue kind: an outline while ON,
  solid while OFF. Flag 0x4 makes the red kind: solid while ON. The course starts ON.
- **The toggle rule**, read from the two dotted-line blocks five updates after each press:

| Hit on update | Updates since the last toggle | State after | Toggled? |
|---|---|---|---|
| (start) | | ON | |
| 182 | | OFF | yes |
| 222, 262 | 40, 40 | ON, OFF | yes |
| 292, 322 | 30, 30 | ON, OFF | yes |
| 342, 362 | 20, 20 | ON, OFF | yes |
| 378, 394 | 16, 16 | ON, OFF | yes |
| 409, 424 | **15, 15** | ON, OFF | **yes** |
| 438 | **14** | OFF | **no** |
| 452 | 28 (14 after the dropped hit) | ON | yes |
| 464 | **12** | ON | **no** |
| 476 | 24 | OFF | yes |
| 486 | **10** | OFF | **no** |
| 496 | 20 | ON | yes |
| 504 | **8** | ON | **no** |
| 512 | 16 | OFF | yes |
| 520 | **8** | OFF | **no** |

  All 22 screenshots agree with the rule in section 1 and none with "every hit toggles". A dropped hit does not
  restart the cooldown (452 toggles 14 updates after the dropped hit at 438).
- **Latency**: the blocks have changed by five updates after the press, four after the hit. The exact figure needs
  per-update logging (the hook).
- Not covered by this run: Y-junction tracks and conveyors changing with the blocks; two hits on the same update
  (the code says they count once).

**A by-product: the player alone advances the area's random generator on land** (NSMBU style; from the existing
draw log, which was active). The main area's generator, starting from its default state, made exactly 100 draws in
the 646 updates, all caused by Mario:

| Return site (main+) | Draws | When |
|---|---|---|
| 0x15f2a08 | 66 | one per update while Mario walked (updates 3 to 68) |
| 0x156e064 | 20 | one per jump, on the update of the jump. This is the site `AGENTS.md` records for the note-block bounce. |
| 0x15f2520 | 14 | update 1, then 13 updates after most jumps, and once later; not identified |

So in this style, walking and jumping on land each draw. A hash design must either keep every generator consumer
out of the area or take its input in a way that does not walk or jump on land. Other styles are untested.

## Tools added

All under `research/secure_hash/tools/`; run from the repository root. They only read outside this folder.

| Tool | Use |
|---|---|
| `course.py selftest` / `info FILE` | Round-trip test; header and area summary |
| `corpus.py [ID...]` | How built-in courses store a part |
| `microcourse.py NAME` | Build a micro-course into `build/micro/` |
| `run_micro.sh NAME` | Run one in the recomp: one hidden instance, low priority, refuses if another is running |
| `shot_state.py RUNDIR` | Read the switch and block colours from a run's screenshots (positions are for `toggle1`) |
| `read_sim.py FILE` | Read the hook's log |
| `reffields.py 0xGLOBAL` | Which fields of a global object each code site touches (`.venv/bin/python -I`) |
| `match_fn.py v1.0.0 0xADDR` | Find a function in the other version (`.venv/bin/python -I`) |
| `fstart.py 0xADDR` | Entry of the function containing an address |
| `decomp.sh v3.0.3 0xADDR` | Ghidra decompile from a private copy of the project (`build/ghidra-*`), so the shared one is never locked |

`build/` is ignored by a `.gitignore` in this folder. It holds game-derived files (the Ghidra copy, generated
courses) and can be deleted.

## What is still open

- The hook is untested (not installed). Per-update latency of a toggle, and whether junctions and conveyors change
  with the blocks, wait for it or for a course that shows them in screenshots.
- The actor update dispatch itself was not located; the despawn check is used as a stand-in.
- Spawn of course actors and the track-junction read were not found in v3.0.3.
- Title-screen play against course play: not addressed. The `toggle1` result is from title-screen play.

## Suggested next step

The deciding question is now local logic (`design_notes.md` section 5.2a): can tokens be XORed and copied without the
global bit? That needs a way to launch tokens at controlled times, which is not known yet, so the next micro-courses
are exploratory: a few short runs each, read from screenshots or, better, from the hook once it can be installed.
