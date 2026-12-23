# CP6-K23-27G: "The Lovely Little Lava Lock"

## Status

- **Stage:** 1 analyze (first pass, 2026-11-16)
- **In one sentence for the player:** How it works is known, but not yet whether it can be opened: you choose when to hit one switch, and 70 fireballs have to be in the right places when the blocks turn solid.
- **Verdict:** not reached. No odds have been counted.
- **Running now:** nothing.
- **Next step:** the open questions named under "State" below, then odds from random switch times in the game.

## About the course

Maker Ceave, uploaded 2026-09-07. SMB1 style, castle, time limit 500. Description:
"Theorycrafting perfect encryption in MM volume 3." Tags Art, Single player. At download (2026-11-16) it had 0 clears
in 504 attempts; the maker's own upload clear took 07:17.415 (`course/level_info.json`). The community tracking
sheet lists it as unbeaten and "cheeseable" (`research/secure_hash/survey.md`, section 6.2). The 15 comments could not
be fetched: TGRCode answered 502/429 and its comments mirror 500 on 2026-11-16.

**Goal:** reach the goal (the castle axe) after defeating all 70 Lava Bubbles (clear condition 0x7A112099,
magnitude 70).

**State (2026-11-16, first pass):** the route, the machine and the lock's check are worked out in smm2recomp (below).
The machine does not use the random generator. Mario's only input is when he hits the ON/OFF switch **before** the
Bubbles are released: after the release he is shut in a tunnel that leads only to the exit (*seen*), so every kill
after that is automatic. (He can instead stay up in his cell and keep toggling, which kills all 70, but then he can
never leave it: "The cheese" below.) **It is a chaos lock**: the maker played an arbitrary
input, watched where the Bubbles went, and placed the blue blocks where they were when the switch flipped, so that
exactly that output clears it. Not yet known: which events did the killing in the maker's run (47 blocks are too
few for one frame of 70 Bubbles: "The maker's output" below), and how exactly the P-switch rider gets pressed.

Everything marked *seen* was observed in smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). Times are pad-script
updates (60 per second). Runs and the title mod are in `extracted/levels/CP6-K23-27G/` (git-ignored): `title_mod`,
`runs/<name>`, and the pads used, `*.pad`. Course data: `python3 -I tools/course_map.py
levels/CP6-K23-27G/course/course_data.decrypted.bin main|sub`. The course was fetched from Wizulus's CDN mirror of
TGRCode (`https://cdn.wizulus.com/mm2/level_data/CP6K2327G`, same for `level_info`) because tgrcode.com itself was
failing; the file's CMAC and CRC check out.

## Layout

Main area (56 x 27). Start at x 0..6 on the implicit start ground.

- **The way in.** Walking right takes Mario over a coin-firing Bill Blaster sunk in the floor at x 9 and into pipe A
  (x 14..15, rows 7..8, mouth facing left). *Seen*: holding RIGHT from the start reaches the sub-area at update ~250.
- **A small contraption under the floor (x 9..11, rows 0..5):** three ?-blocks, a Bob-omb, a note block holding a
  Muncher, a Fire Flower (a mushroom for small Mario). *Seen*: the Bob-omb is crushed at update 9 (death info 5/13)
  and blows up the ?-blocks; the Muncher falls out of the level. It does not feed the counter. Treated as decoration
  for now ("Art" tag); not checked further.
- **A padlock drawn in red ON/OFF blocks and hard blocks** (x 31..42, rows 9..24), decoration.
- **The exit.** Pipe B at (47,24) faces down into an ice-walled column with a one-way wall at row 21..22 and arrows
  down to the axe (goal X 46.5, goal Y 2) with its bridge. Mario comes out of pipe B and falls onto the axe.

Sub-area (48 x 168, vertical).

- **Rows 15..18: the walk.** Pipe A's partner at (3..4, 17..18) faces right into a corridor floored with semisolid.
  "GOOD LOCK!" is spelled in ?-blocks above it (rows 21..25). Door A at (41,15) at the far end. *Seen*: Mario lands at
  (6.5,15) and reaches the door by update ~700 walking (`route.pad`).
- **Rows 34..74, x 6..40: the big room.** Empty but for 29 hard blocks on a 5-tile lattice (rows 38, 44, 71, and
  columns 10 and 36 at rows 51..66) and **47 blue ON/OFF blocks** scattered irregularly (dotted, so passable, while
  the switch is ON). The machine sits in its middle.
- **The machine (x 16..31, rows 49..66).**
  - **The box:** the 70 Lava Bubbles in a 10 x 7 grid (x 19..28, rows 58..64), all **winged** (flag 0x2, not on
    tracks). Above them 11 solid P-blocks (row 65); below them two seesaws (x 18..23 and 24..29, row 57); its side
    walls are two 9-tall Bill Blasters (x 18 and 29, rows 56..64) standing on **fast conveyors** (x 16..18 and 27..29,
    row 55), with one-way walls outside them and dotted P-blocks at (18,57), (19,57), (28,57), (29,57) overlapping
    their bases.
  - **Mario's cell** (x 22..23, row 54): door A's partner at (22,56) with the **ON/OFF switch at (23,56)** beside it.
    Dotted P-blocks at (22,55), (23,55) between them and the cell. Mario stands on a solid P-block at (22,53). A
    winged note block rides a short track at row 53 (x 23.5..27.3), passing under x 23.
  - **Below the cell:** a blue block at (22,52), a red block at (23,51), and pipe B's partner (x 24.5..26, rows
    50.7..52, mouth facing left), the way out.
  - **Two Bob-ombs:** one at (18.5,54) on a solid P-block (18,53), beside a red block (19,53) and a winged hard block
    oscillating on a 2-tile track (x 19.5..21.4, row 53); one at (29.5,50) beside ON/OFF switch (27,50) and the
    start of a long track. Two more ON/OFF switches are at (19,51) and (27,50), both walled in.
  - **Two riders on long tracks**, both starting to the right at 0.75 px a frame:
    - a **P-switch** at (30.5,51): right along row 51, up the column at x 43.5, then up and down the right-hand
      serpentine (x 25..43, rows 79..128) to its end at (35,128) and back. Round trip 22,571 updates (*seen*).
    - a **hard block** at (30.5,50): right along row 50, up x 45.5 to row 132, left, down x 23.5, then the left-hand
      serpentine (x 5..21, rows 80..126) to its end at (21,126) and back. Round trip 25,702 updates (*seen*).

## The machine's timeline (*seen*, run `long`: Mario idle in his cell)

Going through door A reloads the whole sub-area: every actor is created again (new serials) on the update Mario
comes out of the door. So everything below counts from that update, D (733 in `route.pad`), whatever Mario did
before. The ON/OFF state is a course-wide flag and is not reset by the door (not yet checked in the game).

| When | What |
|---|---|
| D | The Bubbles start flying. With wings a Lava Bubble moves along a diagonal, and each thing it hits turns it to another diagonal (from Geitje's `smm2-decomp`); the seesaws tilt under the hits. |
| D + 22,571 | The P-switch rider reaches its bend at (29.9,51) and fires (P active for 540 frames). The P-blocks over the box open and the box's corner P-blocks turn solid, which **crushes both Bill Blaster walls** (death 0/13). Mario's P-block opens and he drops to (22.5,51). The Bubbles fly up and out into the big room. |
| D + 23,110 | P runs out. The left Bob-omb, which had dropped into its P-block's cell, is crushed (5/13) and explodes. No toggle seen. |
| D + 25,702 | The hard block comes back and crushes the right Bob-omb (5/13). The blast hits the ON/OFF switch at (27,50): ON to OFF. **On the next frame six Bubbles are crushed inside blue blocks that just turned solid** (death 0/13; counter 6/70). |
| ~D + 29,800 | Time runs out (update ~30,500 in `long`). |

So with no input the course ends at 6/70.

**After the release Mario can do nothing but leave.** He lands at (22.5,51) in a one-tile-high tunnel (x 22..24,
row 51) that runs right to pipe B. A one-way wall at (21..22, 52) lets him fall in but not jump back, and (23,52) is
solid too: jumps at x 22.5 (`climbA`, `climbB`, from D + 22,970) and at x 23.6 (`climbC`, after the OFF toggle) all
stop 4 px up. The red block (23,51) bars the tunnel while ON, so **the hard block's explosion at D + 25,702 is also
what opens the way out**. Mario cannot toggle again: the switches at (19,51) and (27,50) are walled in, and the
one at (23,56) is above him.

**No randomness:** an idle run under `SMM2_SEED=5` (`seed5`) has every logged actor (Bubbles, riders, Bob-ombs,
seesaws, Bill Blasters, Mario) at the same position as `long` (seed 4) on all 3,940 updates compared (D to
D + 3,939), although the generator was drawn a different number of times.

## The lock

**The check:** a Lava Bubble dies (DieFall) when a block turns solid around it at a P-switch or ON/OFF change: the
game's "press" check runs for every enemy on the frame after either switch flips, and the Bubble's EnemyDB row has
`reaction_pswitch_press` 0 (type 185). Both facts are from Geitje's `smm2-decomp` (credits in the main README); the first was
not checked in the binary. So to count, each of the 70 Bubbles has to
be inside a blue block on a frame the switch goes OFF (or inside a red block when it goes ON, or inside a P-block
when P starts or ends) after the release, before Mario reaches the axe. Other ways a Bubble can die (shell, star,
hammer) are not in the course.

**The input:** Mario's ON/OFF toggles. From his cell he can hit the switch at (23,56) by jumping from x about 23.25,
through the dotted P-blocks (*seen*: `toggle1`, `toggle2`). A toggle:

- reverses the two fast conveyors, which carry the box walls: on OFF both Bill Blaster columns slide one tile
  inward (18.5 to 19.5 and 29.5 to 28.5, within 10 frames), and back out on ON (*seen*, `toggle2`). They shove the
  Bubbles, so every later bounce changes: one double toggle 20 frames apart changed all 70 Bubble positions by update
  1,500 (`toggle2` against `long`). The box is a chaotic billiard (45-degree flights, tilting seesaws), so the
  Bubbles' state at the release is a chaotic function of the toggle times;
- flips the 47 blue blocks in the big room (solid while OFF), which the Bubbles bounce off after the release, and
  kills any Bubble inside one when it goes OFF;
- flips the red block (23,51) under Mario's cell, which bars the way to pipe B while ON.

Trap seen twice: standing at x 23.25 puts Mario over the note block's lane, and the note block bounces him into the
switch again about 20 frames later, so a jump there toggles twice (ON, OFF, ON).

**The way out:** after the release Mario is in the tunnel at (22.5,51). Once the switch is OFF the red block (23,51)
is open: right into pipe B, out of pipe B in the main area, down onto the axe. If he arrives before the counter
reads 70, the axe does not end the course (not tried).

**What that leaves for the lock.** Mario's input is the set of frames, between D and the release at D + 22,571, on
which he hits the switch. It acts through the box walls (and through the blue blocks only by the state it leaves at
the release). The output is decided by the few switch events after the release, all automatic:

- P starts (D + 22,571): Bubbles inside the dotted P-blocks that turn solid die (none in `long`);
- P ends (D + 23,111): Bubbles inside the 11 P-blocks of row 65 (and the others) die (none in `long`); the left
  Bob-omb explodes beside switch (19,51) (no toggle in `long`; whether it can toggle in other runs is open);
- the hard block's explosion (D + 25,702): one toggle; if it turns the switch OFF, Bubbles inside blue blocks die.

The pre-release toggles have to leave the switch ON at the release (an even number, unless a Bob-omb adds one), or
the final toggle turns it ON, which closes the exit and kills only Bubbles inside the two red blocks. So, as far as
this pass sees, an opening input is one whose Bubbles all die in those few events: nearly all 70 have to be inside
the 47 blue blocks on the one frame after D + 25,702. That is far beyond chance for spread-out Bubbles (about one
in twelve was inside a blue block at the toggle in `long`: 6 of 70). It is not chance for the maker's own input,
because the blocks were placed to fit it (chaos lock, above). While the switch is ON the blue blocks are dotted, so
placing them changes nothing in the flight before the flip that turns them solid.

**The maker's output does not look like one frame.** For each frame of `long` from the end of P to the explosion
(one in 50), the fewest tiles that would catch all 70 Bubbles at once, with each Bubble's catching tiles taken from
the press test: at least 57 (sensor `MID`) or 51 (the largest fitting sensor) on every frame, median 62 or 60. A
disjoint set of Bubbles gives the lower bound and a greedy cover the upper; the two agree within one. The level has
47 blue blocks, 45 of them in the open room, and some may be decoys. So the maker's run most likely killed in more
than one event: another flip to OFF (a Bob-omb blast) or presses at the start or end of P. Then the blocks were
placed in rounds, since blocks that are solid between two flips change the flight after the first. Or their one
frame was unusually bunched. Which events count is part of the lock's check and has to be known before a search.

**The maker's clear fits this.** 437.415 s is about 26,245 updates. The release (D + 22,571) and the hard block's
explosion (D + 25,702) are fixed after D; ending soon after the explosion needs D of about 400, a running route
through pipe A and door A (the walking `route.pad` has D = 733, 437.4 s would then fall 190 updates before the
explosion). So the maker's own clear most likely ended on the hard block's explosion, as the design suggests:
that one toggle kills the last Bubbles and opens Mario's exit.

## Would a tree search of states help? (2026-11-16: not to steer; only to share work over short inputs)

Measured on runs `long` and `toggle2` with `bubbles.py`:

- **The box forgets within about 500 frames.** After `toggle2`'s double toggle (~818, ~838), 21 Bubbles moved at
  once (the walls). Then, through the seesaws, every other Bubble was off by 2 to 6 px by update 1,050. Those gaps
  grew about 25-fold in 500 frames, a doubling roughly every 100 frames. All 70 differed by 1,300, and by 1,500 the
  gaps were the size of the box. So anything chosen more than ~500 frames before the release is scrambled by the
  release. The 22,000 frames before that are effectively a random-number generator.
- **No partial progress to keep.** Mario's choices all come before the release and act on the coupled, chaotic box.
  After the release there are no choices. A Bubble that is "good" at some point before the release is not protected
  from the next toggle, so a search cannot fix Bubbles a few at a time.
- **The target is ~70 near-independent ~10% events.** After the release the Bubbles never bounce off each other (of
  1,413 direction changes between 23,900 and 26,400, none came from Bubble contact). A flip to OFF on a frame between
  the end of P and the explosion would have killed on average 6.3 to 8.1 Bubbles in `long` (the spread is over the
  sensor settings in `bubbles.py`), at most 15 to 18 on the best frame. If each Bubble's fate is a ~10% coin, a
  random input opens the lock with odds around 10^-70.
- **What a tree search does buy:** prefix sharing. Because the Bubbles are independent after the release, each
  one's fate can be checked alone, stopping at the first that misses, so the ~3,100 frames after the release cost
  little. An input then costs the frames from its last switch hit to the release, instead of ~25,700 for a whole run.
  Over all inputs with k hits that averages 22,571 / (k + 1): about 3.4x cheaper for k = 2, 4.6x for k = 3. Varying
  only the last W frames before the release costs about W. That is a constant factor, nothing near 10^70. It does not
  prune: no state before the release says anything about the output.

**As a chaos lock, the realistic attack is to find the maker's own input** (or another whose Bubbles all land in the
blocks), not to steer. The search runs over inputs, not states. Prefix sharing is the one thing a tree buys, and it
pays off only if that input is short:

- An input is the frames on which Mario hits the switch between D and the release, an even number of them (the
  switch has to be ON at the release, or the blocks are solid during the flight and the exit stays shut). Each hit
  needs a deliberate jump. Standing at x 23.5 (bounced every 84 frames) is a cheap two-number family of its own:
  where he starts and stops standing.
- The frame matters: a hit one frame later moves the walls one frame later, and that grows into a different output
  by the release. So an input with k hits has about 22,571^k / k! variants. k = 2 is about 2.5 * 10^8, each
  simulated from its last hit (average ~7,500 frames, shared above that) plus a per-Bubble tail that can stop at the
  first miss: about 2 * 10^12 box-frames, which is hours to days on the PC's GPU if a box-frame is cheap. k = 4 is
  about 10^16 inputs, out of reach. So this works only if the maker hit the switch a handful of times or used the
  standing trick.
- It needs an exact simulator of the box (the 70 winged Bubbles, both seesaws, the Bill Blasters on their conveyors,
  the walls and P-blocks), ported from the code as for 3V8-C74-BMF, and the kill events of the maker's run (above).

Still open from this pass:

- **The cheese:** tested, see the next section. It kills all 70 but leaves Mario no way to the axe.
- **Other kill events:** whether Bob-omb blasts kill Bubbles, and whether the left Bob-omb's blast can flip the
  switch at (19,51). This decides which events the maker's output used.
- **The ice:** the axe's column in the main area is walled with ice blocks (x 46 and 49), and the main area's
  contraption holds a Fire Flower. Fire melts ice; an unlikely second way to the axe, not looked at.

## The cheese: kills all 70, but Mario is shut in (tested 2026-11-16)

Ground tiles around the cell (course data, `course_map.load`): the cell is x 22..23, row 54. (23,53) is plain
ground, and the note block's track runs through it and through the ground to its right. The only hole in the floor
is the P-block (22,53). Row 55 is the two dotted P-blocks. The ceiling is the one-way wall at the bottom of row 56
(x 22..23), which lets things fall in but not out, so the door above it cannot be reached from below.

- **Staying up through P:** stand at x 23.5, on the ground tile (23,53), not on the P-block. Walking right from
  22.5 stops there against the wall at x 24. *Seen* in runs `stand` (from D + 70 on) and `standlate` (moved over 50
  frames before the release): Mario stays at (23.51,54) through the release and the whole P time.
- **The switch then toggles by itself.** The note block passes under x 23 every 84 frames (at its left end at
  23,004 + 84k in `long`) and bounces Mario into the switch, so the switch goes OFF once every 168 frames. This
  happens before the release too: standing there from the start is an input in its own right. During P the bounce
  hits the now-solid P-block (23,55) and toggles nothing. With no buttons pressed from then on, **67/70** (`stand`)
  and **66/70** (`standlate`, the same release state as `long`) died by the time-out.
- **Hopping kills them all.** Run `hop` (release state of `long`): from the end of P, a 4-frame jump every 22
  frames at x 23.5, each one striking the switch. 22 dead by 23,990, 51 by 24,516, 69 by 25,310, **70 by 26,410**.
- **But there is no way out.** After the hopping, Mario tried left, UP at the door, jump plus UP, down, and right
  plus jump. He stayed at row 54 until time ran out (death about 30,250, restart at 30,600). The P-block (22,53) is
  the only way down, it is open only during P, and the P-switch fires once. During P the switch cannot be reached
  ((23,55) is solid then).

So **killing all 70 is easy; the lock is the exit.** To clear, Mario must drop out of the cell during the 540 P frames,
and from then on nothing he does can flip the switch. Every kill that counts has to come from what the machine does
by itself after the release: the P start and end presses, a Bob-omb blast that flips a switch, and the hard block's
blast at D + 25,702 (which is also what opens his exit). That is the 10^-70 problem above, unless his pre-release
toggles can buy more automatic flips (for example by sending the left Bob-omb into the winged hard block next to
switch (19,51)) or keep the Bubbles together. The tracking sheet's "cheeseable" most likely means the stand-and-hop
kill, which does not clear.

## Open questions

- How the Bubbles are meant to end up inside the blue blocks together. Next step: log every Bubble's position and
  angle from D to the end in an idle run and in a few toggle runs, and look at how they spread after the release
  (formations, cycles, which blue blocks they cross). Then decide whether a simulator is worth it.
- Whether a left Bob-omb explosion can toggle the switch at (19,51) (it sits two tiles from it), for example when the
  switch is OFF during P, which opens the red block (19,53) beside the Bob-omb and lets it walk to the winged hard
  block. More automatic flips after the release are the only lever left.
- How the P-switch rider is pressed at its bend (its press normally needs a player landing on it). The time is fixed,
  so it does not matter for the lock.
- Whether the ON/OFF state survives going back through door A (it is a course-wide flag): if so, a reset with the
  switch OFF starts the box with its walls already moving in.
- The comments (15) and Ceave's video series ("MM volume 3"), for the maker's own account.

## Files

- `route.pad`: start to door A and through it (Mario comes out at update 733).
- Runs (`extracted/levels/CP6-K23-27G/runs/`): `walk` (into pipe A), `door` (through door A), `idle` (9,000 updates
  in the cell), `long` (34,000 updates in the cell; deaths in `die.txt`), `toggle1`, `toggle2` (one jump under the
  switch, which toggled twice), `climbA`, `climbB`, `climbC` (trying to get back up after the release), `seed5` (idle
  under another generator seed), `jump` (Mario's jump under the door: feet top out at 884 px), `lane` (standing at
  x 23.5), `stand`, `standlate`, `hop` (the cheese). Pads used: `extracted/levels/CP6-K23-27G/*.pad`.

Actor profile ids seen here: 185 Lava Bubble, 49 P-switch, 40 hard block (on a track), 36 note block (on a track),
136 Bob-omb, 62 Bill Blaster, 24 seesaw, 23 one-way wall, 266 door, 67 Muncher, 83 Mario, 242 mushroom, 42 ?-block
(bouncing), 299 the start sign, 301 the goal, 7 the axe (?), 2 (five, no position).
