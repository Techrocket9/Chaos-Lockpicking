# Compound mechanics: interactions that do more than one operation

Runs of 2026-11-11 and 2026-11-12 (the
two-cell chain, the AND arrangement and the five-cell round bit were added last). Follows `local_logic_findings.md`. Nothing from this effort is running.

The question: are there mechanics that perform several logical operations in one event, so that a cipher needs
fewer gates and less field space than one gate per operation (40 to 70 gates for the smallest real cipher)?

**Short answer.** Yes, and far enough to compute one output bit of a real cipher round in the game: a column of
five stored bits read by one walker gave (a AND b) XOR c XOR d XOR k correctly for all 32 inputs. A stored bit can
be read any number of times without being used up, one probe combines several stored bits in one pass, one shell
clears a word, and one toggle moves a word. Operation count and the cap of 2,000 toggles stop being the limit.

What the same run measured is how big and slow that column is: about 230 tiles and 900 to 1,280 updates for one
bit. The live field holds three such columns and the clock allows about 23 passes down each. A cipher round needs
a different set of five bits for every output bit, so as built this is short of even a 16-bit toy, and far short of
a 32-bit block. Two estimates I gave before this run were too optimistic and are corrected below.

All runs: v3.0.3, NSMBU style, title-screen play, one hidden low-priority instance at a time, 35 to 45 seconds each,
about 80 in this round. Read from the draw log (exact creation times, `tools/draws.py`), contact sheets
(`tools/sheet.py`), a colour tracker for positions (`tools/track.py`) and `tools/switch_log.py`. Each result is one
run unless it says otherwise, and none has been checked in normal course play.

## Results

### Reading, combining and writing stored bits

| # | Mechanic | Run | What happened | What it gives |
|---|---|---|---|---|
| 1 | **A stored bit read without destroying it** | `m9`, `m9b` | A red Koopa paced a ledge platform. Goombas set down on the platform were turned back by it and fell off the end they came from (3 of 3). Without the Koopa every Goomba crossed and fell off the far end (3 of 3). The Koopa stayed. | One meeting gives "probe AND bit" at one exit and "probe AND NOT bit" at the other, and the bit can be read again. No copy is needed. |
| 2 | **The same with a lying shell as the bit** | `m14` | A Buzzy shell lying on the platform turned every Goomba back (3 of 3) and did not move. | A stored bit that stands still, so there is no pacing to time against. |
| 3 | **From the other side it is the mirror image** | `m16`, `m16b` | Goombas arriving from the left, walking right: with the shell they went back out the left end (2 of 2), without it across and out the right end (2 of 2). | A set bit reverses the probe's direction and a clear bit leaves it alone, whichever way it came. |
| 3a | **Two cells in a row give XOR** | `x00`, `x01`, `x10`, `x11` | Two cells one above the other, a ledge with a wall under each end of the upper one to catch the Goomba, turn it and drop it on the lower one. All four settings of the two bits: the Goombas ended in the right bin for 00 and 11 and in the left bin for 01 and 10, two Goombas each, 8 of 8. | One probe carries the XOR of the bits it passes in its direction: no toggle, no token used, the bits still there. A pass through both cells took 370 to 450 updates. |
| 3b | **Two cells with one catch ledge give AND** | `a00`, `a01`, `a10`, `a11` | The same without the left catch ledge, so only a Goomba turned back by the upper bit reaches the lower cell. Right bin for 11 only; left bin for 00, 01 and 10; 10 of 10 Goombas. | AND of two stored bits by one probe, both bits kept. |
| 3c | **Five cells give a Simon round bit** | `r0000` to `r1111` | A column of five cells: the AND arrangement on the first two, then three more with catch ledges, lying shells as the bits, one placed Goomba as the probe. Sixteen courses, two columns each, covered all 32 settings of the five bits. Every probe ended in the predicted bin: left for (a AND b) XOR c XOR d XOR k = 1, right for 0. The top three cells are above the screen. | One walker computes one output bit of a Simon round and leaves all five stored bits in place. It took 900 to 1,280 updates and a column 11 tiles wide and 22 rows tall. |
| 4 | **The answer written as a new stored bit** | `m21`, `m21b` | The probe was a red Koopa and the cell had a belt at each end to carry it off. With a lying shell in the cell the Koopa was turned back, rode off the right end, landed on a plain ledge platform below and was still pacing it 500 updates later. Without the shell it rode off the left end. | A red Koopa is both probe and stored bit: setting it down on a plain platform is the write. (In `m21b` it overshot the pit meant to catch it, reached Mario, and the course restarted; the run shows the direction, not the catch.) |
| 5 | **One shell clears a lane** | `m2`, `m4x`, `m6` | A sliding shell knocked out three Goombas and a big Goomba in one pass; in `m4x` two lying shells and a Koopa, and then still toggled the switch. | One control token clears a word of stored bits or probes and is kept. |
| 6 | **One toggle acts on a whole word** | `m6` | Five Goombas each stood on a red dotted-line block. A shell hit the ON/OFF switch near update 198 and all five dropped together. | One toggle moves every token standing on a dotted-line block. |
| 7 | **Every ON/OFF belt reverses on the same toggle** | `m11` | Belts with flag 0x00400000 are the ON/OFF kind (red while ON, blue while OFF). A shell lying on each of two such belts rode to the left wall; both set off to the right within the same 4 updates as the toggle, and back at the next. | The global bit is a direction for everything on such belts at once. |
| 8 | A belt carries a red Koopa off a ledge | `m19`, `m21` | A red Koopa turns round at a ledge when walking, but both a slow and a fast belt carried it off the end. | A way to move a stored red Koopa, and with (7) to move a word of them one way or the other. |

### Clocks, and data reaching the global bit

| # | Mechanic | Run | What happened | What it gives |
|---|---|---|---|---|
| 9 | **A shell in a pit between two switches** | `m20`, `m20b` | With three free tiles between the switches the state changed every 24 to 26 updates, nine times in 200 updates. With two free tiles it changed every 28: the shell hits about every 14 and every other hit falls inside the 15-update cooldown. | A free-running global clock from one blaster shot, about 1,200 ticks in a full level. |
| 10 | A shell between a switch and a wall | `m6`, `m11` | One shell lived the whole run and toggled the switch near updates 198 and 467 (13-tile lane). | The same, slower. |
| 11 | **A walker that can hit the switch: the bob-omb** | `m13` | A bob-omb placed lit blew up between updates 232 and 240 and toggled the ON/OFF switch beside it. An unlit one walking over a burning burner was lit (between 136 and 144), kept walking, and blew up between 368 and 376. | Walker data can reach the global bit, about 230 updates after lighting. |
| 12 | The blast destroys blocks | `m13` | Hard blocks and bricks within two tiles of the bob-omb (steps sideways plus steps up or down) were destroyed, 9 of the 9 that were there; blocks three steps away stayed. The switch stayed. Goombas four and six tiles away lived. A blast about four tiles from a second switch did not toggle it. | A blast station has to be built from parts a blast leaves alone, or stand clear by three tiles. |
| 13 | A big walker presses a P switch | `m10`, `m10b` | A big Goomba walking off a ledge onto a P switch pressed it: P-blocks solid from about update 116 to about 650 (540 updates). A Goomba, a green Koopa and a bob-omb landing squarely on P switches did not. A sliding shell hitting one from the side bounced off. | A second global bit that data can set, but only as a 540-update pulse. |
| 14 | POW block hit by a shell | `m3` | The POW went off, removed three Goombas in another corridor and the shell, and was used up. | A one-use clear of every walker on screen. |

### Sources

| # | Mechanic | Run | What happened |
|---|---|---|---|
| 15 | Pipes holding walkers | `m1`, `m8`, `m9` | One every 60, 120, 180 or 240 updates by colour (red 60, green 180 and blue 240 seen directly), first at update 30, at most 10 alive per pipe. A red pipe holding a green Koopa gave ten, one per 60 updates. |
| 16 | **Pipes holding something that can be stored give one at a time** | `m8`, `m15`, `m21` | A pipe holding a Buzzy shell gave one lying shell and no second in 700 updates, even with a belt carrying the first away from the mouth at once. A blue pipe holding a red Koopa gave one in 760 updates. |
| 16a | **and replace it when it is knocked out** | `m22` | Two red pipes over a lane with a shell running up and down it, one holding a Buzzy shell and one a red Koopa. Each time the sliding shell knocked a token out, its pipe produced another about 50 to 60 updates later: nine replacements in 900 updates. The sliding shell survived every hit. |
| 17 | Pipes and Bill Blasters work only on screen | `m12v`, `m12h`, `m12c` | See "Where parts are live". |
| 18 | Dead ends | `m1b`, `m2`, `m5`, `m18` | A red Bill Blaster has the same 190 clock. Dry Bones, big Goombas and bob-ombs hit by a shell are simply knocked out. Things a belt drives together at its end overlap in one spot: two lying shells, or a shell and a Goomba, do not queue. |

Still no draws from the random generator in any of this beyond the three per new part (Dry Bones draw two more).

## Speeds

| What | px per update | Updates per tile | Run |
|---|---|---|---|
| Goomba walking | 0.50 | 32 | `m9b`, four passes |
| Sliding shell | 1.48 | 10.8 | `local3` |
| Slow belt, a shell lying on it | 1.00 | 16 | `m11` |
| Fast belt, a shell lying on it | 2.00 | 8 | `m11` |
| Goomba on a slow belt, with it | 1.50 | 10.7 | `m4z` |
| Goomba on a fast belt, with it | 2.5 | 6.4 | `m4z` |
| Sliding shell on a fast belt, with it | 3.5 | 4.6 | `m4` (second run) |

Nothing moves against a belt: a Goomba on any belt and a sliding shell on a fast belt ended pinned at the belt's
downstream wall (`m4z`, `m4`). A sliding shell could not even get onto a fast belt running toward it. So a belt is a
one-way lane, five times faster than walking. Belts without flag 0x8 ran left, with it right.

## Where parts are live

- Walkers above the screen are loaded and running through the area's whole height: eight Dry Bones at rows 14 to 25
  were all created on update 0 (`m12b`), and a Goomba at row 20 walked off its ledge and fell into view (`m12c`).
- Beside the screen only about three tiles count: of eight Goombas boxed in one to eight tiles past the edge, two
  were created (`m12b`). The log does not say which two; taking them to be the nearest two matches the clone's
  figure (view plus 47 px sideways).
- **Pipes and Bill Blasters did nothing off screen.** Pipes above the screen (rows 15 to 25) and beside it (one to
  eleven tiles out) produced nothing in 620 updates (`m12v`, `m12h`). A blaster at row 20 and one a tile beside the
  screen never fired in 400 updates (`m12c`).
- So stored bits and walker paths can use about 30 by 27 tiles, two and a half times the visible 24 by 13.5, but
  every source has to be on screen. Measured with Mario standing still at the start.

## Tool-chain findings

- **A belt is stored at the centre of its left-end tile**, not at the middle of its footprint. My belts were
  written with the middle, so the game put them four tiles (for a 9-wide belt) to the right. `microcourse.py` is
  fixed. Seen in `m4x`, where the belts were drawn starting at tile 14 instead of 10.
- **The game refuses a course in which parts overlap** and shows its blank course instead (sky, hills, no parts;
  `tools/draws.py` reports it). Nine refused belt courses are explained by this: the misplaced belt overlapped the
  blocks at its right end.
- **A course holding nothing but blocks is also refused** (`m0`: hard blocks only, no belt). That explains the
  other four refusals (`m4e`, `m4f`, `m4v1`, and a built-in course cut down to its belts, `b017c`). With any one of
  a blaster, a Goomba or a Koopa in it, the same course was accepted (`m4v2` to `m4v5`).
- `tools/builtin_micro.py` runs one of the game's own courses as a test course; the full built-in belt course
  loaded, which is what showed the fault was in my records.
- Reading a run before it has finished gives a false "blank course" (the draw log is written late).
- A walker that reaches Mario ends the test: the course restarts and later creations are from the second life
  (`m21b`, restart near update 600).
- The run folders `m4` and `m11` hold the corrected runs; the refused first versions were overwritten.

## What this changes

Single cells, two-cell chains and one five-cell column have been run. No round and no machine has been built, and
no chain has been run with a red Koopa as the probe.

**The machine these parts suggest.** Bits are lying shells or red Koopas on small platforms. A probe is set down on
a platform and leaves by one end or the other. Each set bit it meets reverses its direction, so its final direction
is the XOR of the bits it passed (3, 3a). Two cells arranged so that only a turned-back probe reaches the second
give AND (3b). Five cells give one output bit of a Simon round, (a AND b) XOR c XOR d XOR k (3c). A red Koopa
probe that ends on a plain platform is the new stored bit (4). One shell clears the old word (5), one toggle moves
a word (6, 7, 8), and the clock for all of it can tick every 25 updates (9).

| | Machine costed in `design_notes.md` 5.2a | With these parts |
|---|---|---|
| Work for one Simon32/64 block | 512 toggles for the ANDs, about 1,500 XORs and 1,500 copies on local gates | 512 probe passes of five cells each; no copies |
| Key schedule (shared by both blocks) | about 1,800 XORs | 448 probe passes |
| Toggles | 1,024 for two blocks, of a cap near 2,000 | a few per round to move and clear words: about 100 to 200 |
| What limits it | toggles, then 40 to 70 gates on one screen | time, live room, storable tokens (below) |

**What the five-cell column measured.**

- *A cell cannot be smaller than five tiles on the grid.* A walker leaves a ledge only when its whole body is past
  the edge and lands about 0.7 tile beyond it (tracked in the chain runs). It needs that landing room on each side
  of the shell, so the platform is five tiles with the shell in the middle. A three-tile cell, which I proposed,
  would drop the walker onto the shell. Four tiles might work with a shell dropped by a pipe, which lands half a
  tile off the grid; not tried.
- *One stage is 11 tiles by 4 rows.* Platform five tiles, a two-tile catch ledge and a wall on each side, and four
  rows from one platform to the next. Five stages with the start ledge and bins are 22 rows: about 230 tiles for
  one output bit. Neighbouring columns can share a wall, so ten tiles a column.
- *One pass took 900 to 1,280 updates*, by which inputs were set (a turned-back probe has the shorter walk). That
  is the first screenshot showing the probe in its bin, with screenshots 20 updates apart.

**The limits, with those numbers.**

1. *Room.* About 30 by 27 tiles stay live, so three columns side by side. A round of Simon32/64 computes sixteen
   state bits and sixteen key bits, each from its own five stored bits: thirty-two columns' worth.
2. *Time.* 30,000 updates divided by 1,280 is about 23 passes down a column if each waits for the last. Several
   probes could follow one another down a column, perhaps one every 270 updates, but each would read the same five
   bits unless the stored bits were moved along between probes, and nothing run here moves a row of stored bits
   one place (things a belt drives together pile up in one spot, 18).
3. *Storable tokens.* A pipe keeps only one red Koopa or one lying shell alive (16), replaces it only once it is
   knocked out (16a), and works only on screen (17). So every bit that is rewritten during the run needs its own
   pipe inside the 24 by 13.5 screen, at four tiles a pipe.

**Where that leaves the candidates.**

| | Round-bit passes needed | Available as built (3 columns, 23 passes each) |
|---|---|---|
| 16-bit toy in Simon's shape (8-bit words, 16 rounds) | 128 for the state, about 96 for the key schedule | about 70, and every pass would read the same bits |
| One Simon32/64 block | 512 and 448 | the same 70 |

- So the toy does not fit as built either. Earlier in this file's history I wrote that it fitted easily and that one
  32-bit block was close; both rested on a three-tile cell and a pass of 300 to 600 updates, neither of which the
  game allows with this way of entering a cell.
- What would have to be found to change that: a way to step a row of stored bits along by one place, so that one
  column can serve a whole word; or a much smaller cell; or a faster probe that still turns round at a stored bit.
- 64 bits and up: nothing here helps.

No mechanic found combines two data words bit by bit in one event. The broadcasts apply one control bit to many
tokens; the many-input XOR is one token visiting cells one after another.

## Not tested

- A chain with a red Koopa as the probe (it needs belts to leave each cell), a four-tile cell with a pipe-dropped
  shell, and several probes following one another down a column.
- Any way of moving a row of stored bits along by one place.
- A probe's timing against a pacing Koopa (a probe set down behind the Koopa would miss it; a lying shell has no
  such problem).
- A red Koopa probe turned back by another red Koopa (seen for Goombas only).
- Three probes reading one stored bit in turn, which is what a Simon round asks of each bit.
- The loaded-entity cap, and anything at all in normal course play instead of the title screen.
- A bob-omb station that survives its own blasts.
- Other styles: every run was NSMBU.

**The run folders named here are not in the repository.** The readers (`draws.py`, `track.py`, `sheet.py`, `bins.py`,
`roundbit_check.py`, `switch_log.py`) need a run in `research/secure_hash/build/runs/<name>`, made as below.

To run a course: `python3 -I research/secure_hash/tools/microcourse.py <name>`, then
`LOCK_HIDE_TITLE=1 research/secure_hash/tools/run_micro.sh <name>` (one at a time; it refuses to start beside another
game instance), then `python3 -I research/secure_hash/tools/draws.py research/secure_hash/build/runs/<name>`.
