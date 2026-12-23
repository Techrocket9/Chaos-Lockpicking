# N7Q-04Y-GSF ("Magikoopa Mania 3"): inputs that open the lock

Two inputs, both run in smm2recomp (the real game code of Super Mario Maker 2 v3.0.3, recompiled for the Mac) with the
course loaded as the title-screen course. In both, the clear-condition counter reads 15/15 after the lock's event, the
goal pole becomes solid, and Mario takes the door, grabs the pole and walks into the castle.

| Input | Found | What the player does |
|---|---|---|
| **Hand-playable** (`hand_*`) | 2026-11-12 | Duck or don't duck on each of 160 note-block bounces. Nothing else. |
| Frame-exact (`draws.txt`, `inputs.txt`, `lock_tas.pad`) | 2026-11-11 | 104 normal bounces, 34 ducks and 111 single-update swim taps. Tool-assisted only. |

## The hand-playable input

| File | What it is |
|---|---|
| `hand_ducks.txt` | One character per note-block bounce, first bounce first: `1` = duck (DOWN held as Mario lands), `0` = bounce normally. 160 bounces: 71 normal, 89 ducked. |
| `hand_bounces.txt` | The same thing as a list a person can follow: one line per bounce with its time, then the input again as runs ("DOWN held for the next 3 landings"). |
| `hand.pad` | The pad script that was run: the real route to the lock (`approach_real.pad`), the 160 bounces, the door and the jump onto the pole. `make_duck_pad.py hand.pad @hand_ducks.txt` rebuilds it byte for byte. |

What the player has to do, and how exact it has to be:

- Enter the last pipe and then press nothing: Mario comes out and sinks onto the note block by himself. From then on
  he lands on it once a second (every 60 updates) for as long as no swim button is pressed.
- For a duck, DOWN has to be held on at least one of the 7 updates from the landing on (about a ninth of a second).
  For a normal bounce it has to be up for all 7. The other 53 updates of each bounce don't matter, so DOWN can be
  pressed or let go at any time in mid-air, and through a run of ducks it can simply stay held. The run used DOWN from
  half a second before each ducked landing to half a second after.
- Never press the swim button, and never press UP before the counter reads 15/15: the door above the note block can
  be entered at any time and is a one-way trip to the goal screen with the pole still locked.
- The last bounce (number 160) is the only one that doesn't matter. Every other one does: a normal bounce on
  number 159, for example, gives 14 instead of 15.
- The switch fires 9 updates after the 160th landing. Then hold UP for the door, walk left and jump onto the pole
  from its base.

Reproducing it:

```bash
python3 -I tools/new_level.py N7Q-04Y-GSF        # fetches the course and makes its title mod
L=extracted/levels/N7Q-04Y-GSF
TITLE_MOD=$PWD/$L/title_mod LOCK_HIDE_TITLE=1 TRACE_LEN=0x10 \
  sh recomp/run_course.sh $L/runs/check levels/N7Q-04Y-GSF/solutions/hand.pad "10650,11370"
```

`recomp_frame_10650.png` in that run folder shows the counter at 15/15 and `recomp_frame_11370.png` Mario at the
castle door. The run exits by itself when the script ends.

What was checked (run `hand2`):

- All 71 normal bounces drew from the lock's generator on the planned updates and none of the 89 ducks did; the lean
  model (`locksim.py`) matched all 8,273 of the lock's draws up to the event.
- Fifteen Magikoopas died, exactly the fifteen the model named. The sixteenth stood on row 1, nowhere near a bob-omb.
- There was no spare: 11 of the 15 stood in a bob-omb's own cell and 4 relied on the wider kill zone (AGENTS.md,
  "Kill zone"), two of them at distances not seen before (16.8 px in dotted cell (59,4); 12.1 px beside the bob-omb
  in (53,2)). The game killed all four.
- The route to the lock is real (no memory edit): `approach_real.pad`, arrival on update 927.

For playing it by hand: `cue_video/` builds a follow-along video of the recorded run and a play-along cut for use at
a console, with a spoken "Down" / "Release" at each of the 69 changes and a tick on every landing (its README has the
timing). The written guide is built by `make_hand_guide.py`.

How it was found: a GPU search over duck-or-not inputs (`gpu/`), about 10 GPU-hours on an RTX 3080 Ti. The first
candidate it produced read 14/15 in the game, which exposed a gap in the kill rule (a Magikoopa that starts to vanish
on the event update survives); this is the second. `SEARCH.md` is a technical account of the whole search.

## The frame-exact input

| File | What it is |
|---|---|
| `draws.txt` | The 104 updates on which a note-block bounce must draw from the lock's random generator (counted as the pad script counts them: Mario arrives in the lock on update 468). |
| `inputs.txt` | The same thing as a list of what Mario does at each of the 138 note-block contacts before the event: bounce normally or duck, and where to tap swim. Times are updates after arrival. |
| `lock_tas.pad` | The pad script that was run. It includes the warp-assisted approach (see below), the lock inputs, the door and the jump onto the pole. |

```bash
TITLE_MOD=$PWD/extracted/levels/N7Q-04Y-GSF/title_mod LOCK_WARP=232:184:322 TRACE_LEN=0x10 \
  sh recomp/run_course.sh extracted/levels/N7Q-04Y-GSF/runs/check_tas levels/N7Q-04Y-GSF/solutions/lock_tas.pad "10200,11000"
.venv/bin/python -I levels/N7Q-04Y-GSF/locksim.py --skips $(cat levels/N7Q-04Y-GSF/solutions/draws.txt)     # what the model expects
```

That run does not exit by itself: the script's clock is Mario's updates, and they stop when the course-clear sequence
takes over (around update 11047).

- Run `sol1`: all 104 bounce draws fell on the planned updates, the lean model matched all 8,275 of the lock's draws
  up to the event, and all 16 Magikoopas died (the model expected 15; the sixteenth stood directly under a bob-omb's
  cell).
- Run `sol1b` (the pad in this folder): the same, then Mario grabs the pole at update 10696, the flag changes, the
  timer tallies down and he walks into the castle.
- Run `sol1_shift37`: Mario idles 37 updates longer before the last pipe, so he arrives on update 505, and every lock
  input is 37 updates later. Same result. So the lock only cares about the moment Mario arrives.
- Its approach is partly faked: the pad walks into the first pipe for real, then a memory edit (`LOCK_WARP`) puts
  Mario at the far door of the fire-bar section. Moved 459 updates later it also clears on the real route (runs
  `real_full0`, `real_full_hide`).

## Cleared on a console, by hand

The course has been cleared on a real Switch with the duck-or-not input, played by hand. That confirms the input on real
hardware, and the title-screen mode as a stand-in for Course World play for this course.

The frame-exact input has still only been run in smm2recomp. Its approach is partly faked (see above), and its
single-update swim taps are not meant for a person.
- The run folders named here (`sol1`, `hand1`, ...) are not in the repository.
