# RRB-LMG-Q4G: "F"

## Status

- **Stage:** stopped (2026-12-05)
- **In one sentence for the player:** No way to open it is known: after your last input, 60 icicles in a row each have to hit within a thirtieth of a second.
- **Verdict:** stop. A clear by chance is about 1 in 10^64, and nothing that shortens that was found ("Where it stands").
- **Running now:** nothing.
- **Next step:** none without a new idea. See "Attack strategy" for what has been tried.

## About the course

Maker ThePsycrow, uploaded 2026-09-18. SMB1 style, ghost house (the sub-area is desert), time limit
500. Description: "Input (code): Springs bounce you up to blocks etc. Output: 60 1-frame kills". Tags Technical,
Single player; Expert. At download (2026-12-02) it had 0 clears in 8 attempts (7 plays, all seven of them co-op
matches, no comments; 24 attempts a day later); the maker's own upload clear took 08:18.933, which is 498.9 of the
500 seconds (`course/level_info.json`). It is his second upload of the level: the first (TG3-PP3-W3G, 2026-09-12,
deleted) is an earlier design and is kept in `course_TG3-PP3-W3G/` ("The deleted first upload").

**Goal:** reach the goal after defeating 60 Goombas (clear condition 2131209407, magnitude 60).

**State (2026-12-05):** the route, the machine and the check are worked out in smm2recomp (below). **No
attack that clears the level is known, and no line with real odds is left** ("Where it stands", at the end of
"Attack strategy"). Every line against the lock itself has been followed to a measurement and fails. The one line
that had odds was to guess the maker's own code, whose form is known (spring-timed: one standing place per pass of
the springs) and which is tested exactly in the game (`warp_codes.md`; 0.87 s a code since the afternoon, about
99,000 a day). **About 10,000 plain codes are run** (the rows in order, each swept one way; four to six rows;
top-down, bottom-up and round by the shaft on the right, that route with every sweep in one variant; cut at pass 37
or run to the last pass; the roof's coin blaster standing or knocked off). **Two pass the first four drops, none
five.** That line rests on his code being a pattern a person would choose. The later judgement (2026-12-04) is
that it is not: the maker almost certainly drew each level's code with a secure random generator, separately for
each upload. If so, no family of plain codes holds it, and his deleted first upload is no guide to it (that work
was stopped the same day). **The lock was then searched for structure** (for
symmetries or a way to reverse the combination; `structure.md`): the key is now exact (424 ways a shaft star can
come out of the pen, about 10^55 keys with 37 stars), the machine forgets a disturbance of the seesaw's speed but
never a star's clock, the smallest change of one star re-draws the first drop two times in three and every drop
from the third, and nothing a star keeps shows in the output. It is a hash of the key; no structure opens it.
**Two more directions were probed** (`structure.md`, "Working backwards from
the output" and "A tool-assisted key"). Working backwards from the output: a required stretch time narrows the seesaw's angle at the Goomba's entry to 0.60
of its spread and says nothing of the seesaw 100 or more updates earlier (21,014 crossings); further back the
outcome sits in all the stars' clocks, so there is no small state to work back to. A tool-assisted key: frame-exact
input adds keys (about 10^112, some 10^48 of them clear) and no control; after the release Mario has the one-update
choice already counted; changes of two stars designed to cancel are as rough as single ones (`pr_A`, 102 runs);
finding a clear is still 10^56 to 10^62 full runs. What would break the lock for a tool-assisted run is the cell
(the icicle is tripped by Mario's x going below 234.5), not the key. **Read once more on 2026-12-05** (can a
video game lock really be this strong? `structure.md`, "Where the mixing is, and what each usual attack would need"). Four more
ways round the key are closed: the Goomba shot refused at 12,325 is the area's cap of 100 loaded enemies and
objects, which binds for two updates and never again; the gameplay random generator does not reach the machine; the
icicle cannot be tripped from the star room (it needs Mario below it, and in the cell the line he must cross is the
middle of 0.012 tile of play at the top of a conveyor shift); and when he starts is no input (a start 60 or 61
updates late is the same run, shifted). Where it mixes is measured: each star's landing is rounded to a whole
update, and the sum of those roundings is all a star keeps of a run. Why it holds is plain: it is a slow one-way
function (300 seconds and 17,700 updates of mixing for one key), the whole key is loaded before it starts, the
player is shut out once it runs, and it asks for more bits (222) than a hand-entered key has (182). Trying every key
a person can enter would take 10^46 to 10^48 GPU-hours (`structure.md`, "The lock in bits, and what brute force
would cost"). A star alone is no obstacle: with the arm's angle given, one line tells its landing on 13,462 of
13,472 flights, and with nothing given it is a clock off by 6 updates at the first drop; the lock is the loop through
the arm (`structure.md`, "A star as a function"). It falls to his
key, to a family of keys small enough to enumerate that holds his, or to a flaw in the cell that nothing so far
shows. What the trials have taught is all about
the *kind* of code his was ("Attack strategy", "All trials read together"):

- **The first drops read the seesaw's slow load, not yet chaos:** the number of stars, the one more Goomba that is
  fired at 12,325 when the roof blaster is dead, and where the Dry Bones sits on the left arm (a wall and the lift
  move it; lever arm 3.0 to 6.3).
- **His code very likely put 32 to 40 stars on the seesaw, most likely 37 or more, which is a block at every pass
  of the 200 seconds or nearly** (133 codes run through all 60 drops: the stored times get more likely with every
  class of more stars, in both blaster states, and are as likely as a class's own members from about 31 stars up;
  the best class is the top one that one block a pass can reach, 37 to 39 with the blaster off).
- **His Dry Bones was near the pivot through the first drops.** The reading of 2026-12-04 morning, "at the far end
  from about drop 3 on", is withdrawn: the swing that sends it out makes the first target 39 updates late, in every
  one of 127 codes.
- **The arrival times at each early drop fall in a few sharp branches with a hard fast edge**, and his times are on
  that edge at drops 1 and 2 (the fastest crossing there is). Every family run is off in the same way at drops 3, 4,
  6 and 7, which the star count, the blaster, late stars and the Dry Bones' place do not explain.
- **The blaster is not settled; off is somewhat ahead.** Over the first eight drops the best class with it off (37
  stars or more) is about 20 times as likely as the best with it standing (32 or 33 stars), and over all 60 drops the
  top classes with it off lead as well. The route by the shaft knocks it off by itself.

The guessing's rate is 99,000 codes a day in the game since the afternoon of 2026-12-04 (codes that begin the same
share that part of the run, and a trial ends at its first missed drop), against families of 10^5 to 10^6 for "every
pass, six rows, each swept in one of a few plain ways": two to three days for the rest of those, **not started**
("Where it stands"). No simulator and no long search (owner, 2026-12-02: strategy first); 24 full-length runs of one
game instance (about 5.5 minutes each), many short ones and the trial loop's batches.

- **It is a chaos lock with a narrow window, sixty times.** A falling icicle is dropped at 60 fixed times; each
  drop has to kill a Goomba that is passing under it on a fast diagonal conveyor at the right update. When each
  Goomba passes depends on a seesaw it walks over, and the seesaw is rocked by Super Stars bouncing on its other
  arm. The input is which stars Mario released, and when, during the first 200 seconds.
- **The input is a multiset of phases.** Stars do not touch each other. Each one ends up waiting in a pen in a
  periodic orbit of **462 updates**, until the pen's floor is destroyed at update 12,233. So what a star contributes
  is one phase out of 462. A jump releases a block as well as a spring does, so any phase can be had (`many_stars.md`).
- **A kill is a two-update window, three with Mario's help.** The target Goomba has to reach x 232.5 14 or 15
  updates after the icicle leaves (16 sometimes; `star_effects.md`). In his cell Mario can make any drop one update
  late by holding LEFT, chosen drop by drop, and nothing else (`cell_inputs.md`). A drop kills about once in 32 with
  0 to 3 stars and once in 15 with 16 or 32 (once in 11 to 12 with LEFT used well).
- **The machine is chaotic at every star count tried** (0 to 3, 16, 32, 50, 67, 100): two inputs that differ in one
  star are a degree apart within 160 to 360 updates of the first difference and ten degrees within 190 to 730; star
  effects do not add; the seesaw is never held and almost never at rest, not even with all 100 stars, when its left
  arm is down more than half the time; stars hardly merge (`star_effects.md`, `many_stars.md`, `more_stars.md`).
- **The maker's input very likely had roughly 32 to 50 stars**: the statistics of the lock's 60 stored times (the
  lift's 426-update pattern and its phase, the spread, the alternation) are those of the 32-star runs and nearly
  those of a 50-star run; a 67-star run fits clearly less and the 100-star runs not at all (`many_stars.md`,
  `more_stars.md`). He has given no footage or hint of it. Sharper since the evening of 2026-12-03: the first drop is
  passed only by codes with about 26 to 33 stars in the pen ("Attack strategy", "The first two drops count his stars").
- **Nothing gets around the lock** (`cell_inputs.md`, `star_power.md`, and "Attack strategy"): no second way to
  kill a Goomba, no way out of the cell or into the machine, no drop without Mario in the cell. A Super Star taken
  for himself does not help: it runs out before the first Goomba reaches him, and the maker closed that route
  between his two uploads.
- **The code has not leaked anywhere looked** (2026-12-03): not on the web, not in the course file's unused space
  or header, not in the level's text, not in the maker's other uploads, not in his deleted first upload of this
  level (a different machine with its own stored times).

Everything marked *seen* was observed in smm2recomp (v3.0.3, title-screen play, `SMM2_SEED=4`). Times are pad-script
updates (60 per second). Positions are in tiles, y up, an actor's position being the middle of its bottom edge. Runs
and the title mod are in `extracted/levels/RRB-LMG-Q4G/` (git-ignored): `title_mod`, `runs/<name>`, `pads/`.
The course was fetched from the Wizulus viewer's mirror of TGRCode (`https://smm2.wizul.us/mm2/level_data/RRBLMGQ4G`,
same for `level_info`) because tgrcode.com answered 502 for every course on 2026-12-02; the file's CMAC and CRC check
out (SHA-256 of the `.bcd` d58048dc...994a4c).

## What the maker and the video say

The maker's own summary of the level (published with it), in short: it is meant to push precision killing as far as it goes,
with 60 kills of one frame each and no unintended second solution. Springs on tracks bounce Mario up to free the
stars, and the timing and order matter. A blaster at the top can be killed at any time and changes how the stars there
move. The stars move a seesaw, and that sets when the Goombas pass the icicle. Holding left in the cell shifts the
icicle a little on some kills, which is an extra input. A run with no kill at all is possible.

A video about the level (its transcript was read the same day) adds:

- How the lock was built: the maker chose a code, recorded when the Goombas passed the icicle with it, and then
  placed each of the corridor's springs by hand so that it trips the icicle on exactly that update. So the 60 drop
  times are the lock's stored output, and they can be read off any run (table below).
- Its estimates: input 100!/50! (311 bits: 100 blocks hit over 50 spring cycles), output 20^60 (260 bits, from "about
  3 Goombas die by chance" in a few test runs). Both are rough; see "How hard is it".
- The game cannot hold more than 100 stars at once, so at most 100 of the 104 blocks count.
- The level's text says to enter the code within 200 seconds and that it is not a music level.

**No leak of the code.** The maker has been careful to give no footage or hints for the combination. The community's chat has nothing from him about it either (searched the same day). So the maker's own input cannot be had from outside the level.

**Where else it was looked for** (2026-12-03, all without the game; nothing found):

- **The web**: searches for the course ID and the lock's words: nothing about the code.
- **The course file**: every unused slot of every table in both areas (objects, sounds, snakes, clear pipes,
  creepers, expanding and track blocks, ground, rails, icicles) and the reserved tails are zero, header bytes
  0x34..0xF0 too. The header's clear-check fields (0x1C tries, 0x20 time in ms) are 1 and 498,933. The one sound
  effect of the sub-area (id 38) is at tile (211, 25), the top of the shaft.
- **The file's object order**: the 104 ?-blocks are in building order (rows 24, 22, 20, 18 at columns 220, 222, 224,
  226 and 228..233 first, the spring columns and column 218 later, (228..232, 26) last): design history, not a code.
- **The level's text**: the corridor says "ENTER CODE WITHIN 200 SECS" and "NO, THIS ISN'T A MUSIC LEVEL."; the main
  area's 33 dotted-line blocks draw an "F" in a ring. (33 is close to the star count the statistics point to; no
  mapping of that drawing onto the 6-row star grid was found.)
- **The maker's other uploads**: eight, of which two are locks, this one and
  "A little hunk of chaos" (9DN-B4P-RHF, 2026-09-03, 8 Dry Bones, 0 clears in 210 attempts; the first half of the
  video). No preview or test version of "F" among them.
- **The community's list of chaos locks** (a Google Sheet,
  `docs.google.com/spreadsheets/d/1peK2K2YJ1YSbbvYt7aexBwQ4UKxNHwhxrGbXvjmWlt8`, 101 levels): both of his locks are
  rated "very hard", with no comment. It also lists **a deleted earlier "F", TG3-PP3-W3G**, and two deleted
  uploads of his called "A little TASte of Chaos" (R95-H10-GSF, PGD-PRP-FFF, marked "TAS").

## The deleted first upload (TG3-PP3-W3G)

Found 2026-12-03 through the list above. The Wizulus mirror still serves it (`level_data/TG3PP3W3G` and `level_info`
on `smm2.wizul.us` and `cdn.wizulus.com`, the same bytes on both; CMAC and CRC check out; SHA-256 of the `.bcd`
c06d8bbf...9a0fd6). It is in `course_TG3-PP3-W3G/`; `python3 -I levels/RRB-LMG-Q4G/versions.py` prints everything
below. It was run in the game on 2026-12-04 and then dropped ("Run in the game, and dropped", at the end of this
section); the table and the list below are from the course files alone.

| | First upload (TG3-PP3-W3G) | Live (RRB-LMG-Q4G) |
|---|---|---|
| Uploaded | 2026-09-12 | 2026-09-18 |
| Name, description, clear condition, main area | the same (same creation id in the header: one course file, edited) | |
| Timer | 470 | 500 |
| His upload clear | 07:47.366, on the **third** try of the clear check | 08:18.933, on the first |
| Corridor text | "ENTER CODE WITHIN **3 MINUTES**" | "ENTER CODE WITHIN 200 SECS" |
| ?-blocks with a star | 110: column 227 has six too | 104: column 227 is donuts, a coin blaster and the hidden block |
| Springs in the star room | ten, in the even columns 218..236 | eight, in the odd columns 219..235 |
| Vines at x 226..228 (a ladder through all gap rows) | none | there |
| Pen (from the map) | under two one-way walls and a grinder; one cannon and a donut under it | under a bumper; two cannons |
| Star column over the left arm | x 212..214 (hard column at 215) | x 212..215 (brick column at 216) |
| Seesaw | no note block at its pivot; other slopes and hard blocks under it | note block (218, 3) |
| Lift | 4 wide | 3 wide |
| Clouds under the icicle | three, in a diagonal ((231, 9), (232, 10), (233, 11)) | one, (232, 10) |
| One-way wall on the chute's left (the Goombas' way in) | rows 11..12 | rows 10..11 |
| Exit conveyor (x 236..239, row 9) | open to the chute, under the four fixed icicles | the same, with a bumper in the opening |
| Over the cell | a grinder on a track | a big Muncher on a track |
| Walls at x 232, 234 and 239 | hard blocks | bricks holding a coin |
| Corridor | 61 springs and the P-switch | the same count; 60 of the springs and the P-switch placed elsewhere |

By count: 585 of the sub-area's objects are in both versions, 218 only in the first and 271 only in the live one;
all 60 + 1 corridor springs moved, and a third of the track pieces.

What it says:

- **It is an earlier design of the same lock, not the same lock.** The star room's springs and blocks, the pen, the
  seesaw's surroundings and the kill spot all differ, so the same button presses give different stars and the same
  stars a different history. Its 60 stored times are its own (not read: that needs one run of it) and are a second,
  unrelated output of whatever code he used then. Neither version's code can be read from the other.
- **He rebuilt the whole output in under six days**: 60 springs placed to the update again. With a run of 8 minutes
  for every check, that points to an input he can repeat exactly and easily, many times over. (He also has deleted
  uploads marked "TAS", so scripted input cannot be excluded for his testing; the level itself is listed as a
  normal one.)
- **The opening on the chute's right got a bumper.** In the first version nothing but the fixed icicles stood
  between the chute and the exit conveyor, where every Goomba arrives; the icicles stop a plain Mario, not an
  invincible one. The live version adds a bumper, and `star_power.md` found exactly that bumper throwing an
  invincible Mario back. *Inferred*: he saw the Super Star route and closed it.
- **The first version took him three tries to clear, the live one a single try.**
- The mirror keeps deleted courses, and the list names them: the way to look for earlier uploads of other locks.

**Run in the game, and dropped** (2026-12-04; `warp_codes.md`, "The first upload run in the game"; `v1_code.py`).
The thought was a second target for the guess: a code of his found there would show how he chooses codes.

- It runs in the trial loop as the live level does (its own title mod; a trial equals the plain run drop for drop).
  Its pen opens at 11,010 and its 60 drops are at 11,347 to 28,028; 74 Goombas, fired on a fixed timetable.
- **Its machine is chaotic too, in a narrower band**: with 0 to 31 stars every target comes 4 to 41 updates after
  the icicle leaves, a kill needs 12 to 15, and 306 of 1,440 drops kill (one in five by chance, against one in 15
  live). The first reading from the course file, that it might be tame, was wrong.
- 225 plain codes of its room (two of four families, the second cut short): none kills at the first two drops.
- **Dropped** the same day: the maker almost certainly drew each level's code separately at random. Two codes drawn
  apart share nothing, so nothing found there bears on the live code. Not to be taken up again.

## Layout

**Main area** (24 x 27, ghost house). An "F" drawn in dotted-line blocks. Start at x 4.5; a pipe at (6..7, 2..3)
facing left is two steps to the right and leads to the sub-area. The return pipe at (14, 1) faces up beside the goal
(goal X 14.5). *Seen*: holding RIGHT enters the pipe at about update 110 and Mario appears in the sub-area at about
200, at (2.2, 25.06).

**Sub-area** (240 x 27, desert, fast autoscroll: 2 px an update).

- **x 0..207, the corridor.** Its floor is row 25, along the top. Under it, text in hard blocks (rows 19..23) and a
  track network that carries **61 sideways winged springs** and one P-switch (starts at (35.5, 24.5)). The scroll
  pushes Mario along; he needs no input but RIGHT. The springs and the P-switch arrive at the machine one after
  another over the whole 500 seconds: they are the lock's clock.
- **x 208..239, the machine** (`python3 -I levels/RRB-LMG-Q4G/machine_map.py`; legend in the script's header):

```
 26 ........#....dQQQQQQQQQ^QQQQQQQQQ=M=
 25 #####SSS.....||_______|||T_T____|<<H
 24 .....SSS.....dQQQQQQQQQBQQQQQQQQQ<<H
 23 =.=...##.....||.......|B|....T...=|H      star room: x 217..236, rows 15..26
 22 ..=...##.....dQQQQQQQQQBQQQQQQQQQ=|H      Q ?-block with a star, d donut, T spring on a track,
 21 ..=...##.....||......T|B|......T.=|H      B the coin blaster of column 227, ^ hidden block
 20 ..=...##.....dQQQQQQQQQBQQQQQQQQQ=|H
 19 =.===.##.....||....T..|B|........=|H
 18 ......##.....dQQQQQQQQQHQQQQQQQSSS|H
 17 ......##UUU<<||..T....|||......SSS|H      U bumper over the pen (x 212..214)
 16 ......##UUU<<dQQQQQQQQQdQQQQQQQ||||H
 15 ......##UUUSSS.T.......|......||=##=
 14 ......##...SSS#########d#####d=vvWW=      floor of the star room; W Thwomp, O ON/OFF switch
 13 ......##...yH:H||________|||IX=vXWYO      y Dry Bones; (235,13) Mario's waiting spot (a red dotted block)
 12 ......##:AAAHBH||........|||I==.X===      A the two cannons whose tops are the pen's floor; I the icicle
 11 ......##AAAAHB..|........||..>>.iiii
 10 ......##....HB..|.....ZZZZZZc>>.iiii      c the cloud under the icicle; Z the diagonal fast conveyor; i fixed icicles
  9 ......##....HB........ZZZZZZZZH.UUUC      C the exit conveyor (x 236..239) under the bumper U: the Goombas' way out
  8 ......##..B.HB........ZZZZZZZ=HYX==H
  7 ......##..B.HB.=......ZZSSSSSSH.X##H      B at x 214: the Goomba blasters' track column
  6 ......##..B.HB........ZZSSSSS=H<X#MM      B at x 217: an 11-tall blaster, crushed at 12,234
  5 ......##..B.HB........ZZSSSSHS><<#MM
  4 .....LLL..B.HB........ZZSSSSHSvvB##H
  3 ......#RRRRRRRNRRRRRRRZpSSSSHSvvB##H      R the seesaw (pivot (218.5, 3.5), 15 wide), N note block at its pivot
  2 ......#SSSSSS#SSSSSSSS#pp.DXH.BDB##H      Mario's cell: x 235, between the two B, on the conveyor C (x 233..236)
  1 ......#SSSSSS#SSSSSSSS##...XH.BDB##H      D the two exit P-doors, pp the exit pipe
  0 ############====SSSSSS#####XHCCCC##H
          1         2         3
    456789012345678901234567890123456789
```

## A run, in order

Times from the reference runs (`runs/cell1`, zero stars; `runs/stars3`, three stars; `runs/wait1`, Mario left in
the star room). All *seen*. The timer loses a second about every 60.4 updates (469 at update 2,000), so update
12,233 is the timer reading about 300: the "200 seconds".

| Update | What happens |
|---|---|
| ~110, ~200 | Mario enters the pipe; appears in the sub-area's corridor. |
| ~1,900..1,940 | The scroll (exactly 2 px an update) has pushed him to the machine; he comes off the corridor's end at (211, 25), falls down the shaft x 212..216, lands on row 17 (1,940) and comes to rest at x 218.80 (from 1,976) in the star room's gap row 17. That is the **walking entry**: any way through the corridor that has the screen's left edge pushing him at its end gives it (RIGHT held, or released early: no difference seen), and every run here but one uses it. **Running is another entry** (`sc_corr_run`, 2026-12-03: RIGHT + Y held from the start): he runs up against the screen's right edge, 22 to 23.5 tiles ahead in an 80-update sawtooth, comes off the end at 1,720, lands on **row 19** at 1,760 (x 217.10) and, still running, is lifted once on the way (by the eighth spring, at x 235.2..235.9, 1,903..1,917: one star) and stands against the right wall of row 19 (x 236.51) from 1,930. Where exactly he lands depends on the sawtooth's phase, so on the update he started to run. |
| 1,985..1,989 | A brick on a track comes down column 227, crushes the Bob-omb at (227.5, 14) and is destroyed; the coin blaster of column 227 then rides up to row 26. Start-up only. |
| to 12,233 | **Input phase.** Mario moves about the star room and releases stars. By 12,233 he has to stand at the waiting spot (235.5, 14). |
| 12,233 | The first corridor spring knocks the sideways Thwomp at (238, 13) into the ON/OFF switch at (239.5, 13). The switch is hit twice, 16 updates apart, so the state goes ON, OFF, ON. For those 16 updates the dotted-line blocks are solid: they crush the two cannons under the pen and the tall blaster at (217.5, 3) (12,234). The pen's floor is gone and every star in it, and the Dry Bones, fall onto the seesaw's left arm. The red block under Mario vanishes and he falls to his cell at (235.5, 1.0) (~12,290). |
| 12,301 on | **Output phase.** Goombas are fired at (217.0, 6.05), one about every 149.5 updates, 122 in all. Each bounces on the note block at the seesaw's pivot, walks the seesaw's right arm, rides the diagonal conveyor up past the cloud and icicle (about 300 updates after it was fired) and leaves the level off the right edge. |
| 12,754 .. 29,963 | Sixty more springs hit the Thwomp (table below). Each hit reverses the conveyor under Mario for 16 updates, which carries him one tile left and back; that trips the icicle, which leaves its place 42 updates after the hit. **60 drops.** |
| 30,071 | The P-switch arrives at (238.5, 25.16) and is pressed: P-blocks crush the Thwomp, and the two P-doors by Mario's cell become doors. He takes door (235, 1) to (230, 2), the pipe at (228, 2), and comes out beside the goal. About 4 timer seconds are left after the last hit. |
| ~30,300 | Time up. (On the title screen the course restarts at 30,526.) |

**The 60 + 1 switch hits** (first update of each pair; the same in every run, as nothing Mario does reaches the
corridor): 12233, then 12754, 13007, 13319, 13619, 13880, 14216, 14485, 14746, 15104, 15339, 15640, 15957, 16251,
16514, 16831, 17094, 17384, 17716, 17989, 18300, 18555, 18877, 19156, 19454, 19759, 20034, 20319, 20654, 20907,
21181, 21495, 21782, 22062, 22386, 22657, 22941, 23260, 23530, 23823, 24116, 24437, 24685, 24976, 25320, 25556,
25860, 26177, 26466, 26728, 27065, 27335, 27593, 27940, 28208, 28494, 28792, 29095, 29390, 29672, 29963. Intervals
235 to 358. Each spring leaves the level at the right edge about 171 updates after its hit.

## The input: the star room

- **104 ?-blocks, each with a Super Star**, in rows 16, 18, 20, 22, 24, 26 (columns 218..226 and 228..234 in all six
  rows, 235..236 in rows 20..26), with one-tile gap rows 15, 17, .. 25 between them. Donut columns at x 217 (rows
  16..26) and x 227 (rows 14..24), with vines.
- **Eight springs on vertical tracks** bounce Mario's head into the block above him when they pass his gap row. Seven
  travel y 14..26 at x 219.5, 221.5, 223.5, 225.5, 229.5, 231.5, 233.5 (1.5 px an update, 128 updates one way, period
  256; first turns at 1862, 1857, 1851, 1846, 1835, 1958, 1953: the first five at the top, the last two at the bottom,
  so all seven are at the top at 1862, 1857, 1851, 1846, 1835, 1830, 1825 modulo 256 and form **one slanted line**,
  a quarter tile lower per column to the left, that sweeps up through every gap row once per period) and one y 18..26
  at x 235.5 (85 one way, period 170, first turn 1905, at the bottom). *Seen* (`f218`, `wait1`, both logs): at rest in
  row 17 at x 218.80, Mario is lifted by the spring at x 219.5 from 2,015 to y 17.78 at 2,023, is back at y 17.25 at
  2,024 and on the floor at 2,029, and the star of block (218, 18) appears at 2,034; walking right in row 17 he is
  lifted at x about 231.0 by the spring at x 231.5 and (231, 18) and (230, 18) both appear at 2,258; standing
  against the right wall of row 17 (x 234.51) no spring reaches him (seven periods, `wait1`).
- **What a pass releases** (`spring_codes.md`, probes `sc_p*`; *seen* in rows 15 and 17, and for two springs in row
  19). A spring's up-pass lifts Mario only if his x is within **13 px** of the spring's middle (lifted at 0.806
  tile, not at 0.813; his half-width is 7.9 px, so it takes about 5 px of overlap). The lift bumps the block over his
  middle, or **two blocks if he is within 2 px of a block boundary** (double at 0.120 tile, single at 0.131). So:

  | Block column | Where Mario must stand (px from the column's left edge) | Spring |
  |---|---|---|
  | right over a spring (219, 221, 223, 225, 229, 231, 233) | 2..14: **12 px** | its own |
  | between two springs (220, 222, 224, 230, 232) | 2..5 by the left spring, 11..14 by the right one, 5 or 6 updates earlier; **5..11: nothing** | a neighbour |
  | 218 and 228 (11..14), 226 and 234 (2..5) | 3 px (Mario lands at 12.75 under 218) | 219, 229, 225, 233 |
  | any boundary | within 2 px: both blocks, at once | the one reaching him |

  The down-pass does nothing; a bonk never moves him sideways; under a used block he is lifted the same and nothing
  is released. The star appears 14 updates after the bump: at the spring's bottom turn (y 14: 1,734, 1,729, 1,723,
  1,718, 1,707, 1,702, 1,697 + 256 k for the springs at x 219.5 to 233.5) + 19 in row 15, + 44 in row 17, + 65 in
  row 19, + 83 in row 21, + 108 in row 23, + 129 in row 25 (all six *seen*, `warp_codes.md`). Every bonk of every probe
  and run came at the predicted update. **The eighth spring** (x 235.5; *seen* 2026-12-04, `e8_probe` and the 42
  single-star trials of `tr_e8`) turns at its bottom (y 18) at 1,905 + 170 j and bumps the four blocks over it, (235,
  20), (235, 22), (235, 24) and (235, 26), from gap rows 19 to 25: the star appears 19, 44, 65 and 83 updates after
  the turn (the same four numbers as the long springs' first four rows). Their journeys to the pen are 756, 725 and
  425 updates for the first three, the same at every one of eleven turns tried (2 to 53); the star of (235, 26)
  comes out on the roof's right half, so it reaches the pen only with the roof blaster gone (414 updates, eight
  turns) and is shut in up there otherwise. Its 170 against the line's 256 means these four blocks can be taken
  between two passes of the line without losing one: with them a code of one block a pass has up to 44 stars. **(233, 14) in row 15's floor is a donut**: it drops 47 updates after he
  first stands on it and is back 120 updates later, and Mario in its hole died both times he got there (a spike
  trap, object #501, is the tile under it). **The other floor donut, (227, 14), is no hole** (2026-12-05,
  `d_donut227c`: Mario placed on its middle, x 227.50): it drops after 47 updates like the first, falls out of the
  level and is back 136 updates later, three times over, and Mario stays at y 15.0 throughout. The tile holds
  three objects, the donut, the Bob-omb of the start-up and the foot of the vine, and it is also in the cap of a
  mushroom platform (#855, x 224..228, row 14; a second one, #418, has its cap a row lower): with the donut gone he
  stands on the cap (the white tile with the vine in the screenshots). An earlier note said this donut does not
  fall; it does, and it makes no difference.
- **A jump does it too** (`many_stars.md`, *seen*): in a gap row, a jump of small Mario hits the ?-block over his
  head, with no spring. Walking right and jumping every 9 updates empties a row in about 200 updates. So a release
  can be timed to the update, and the input is finer than "which block in which spring cycle": any pen phase can be
  had for any star. *Inferred*: the maker's own code is spring-timed all the same, since he had to enter it by hand
  (jumps are exact to the update, a spring's bonk does not depend on when Mario arrives under the block), and the
  video counts it as one block per spring cycle. **A bump moves any star passing over the bumped block** (its
  journey changed by up to 114 updates), so the journey time belongs to the whole input, not to the block alone.
- **A star's way out** (*seen* for three stars): it rises out of the block for about 36 updates, then moves at 1 px an
  update, sliding along its gap row; it goes **up through the donut columns**, a row at a time, leaves row 25 to the
  left at x 217, hops over the top (y up to 27.5), and falls down the shaft into the **pen**: x 212.49..214.51, y
  13.0..15.54, the tops of the two cannons at (212..215, 11..12) under the bumper. The journey took 473 updates from
  block (218, 18), 843 from (231, 18) and 859 from (230, 18).
- **In the pen a star is periodic:** it turns in x every 33 updates and bounces every 42, so its whole state repeats
  every **462 updates** (lcm of 66 and 42). Stars pass through each other. A star's contribution to the output is
  therefore its phase at 12,233: the update it entered the pen, modulo 462. Which block it came from and in what
  order no longer matter, except through that time. (**Not quite, for the top row**, 2026-12-04: of 87,662 pen
  entries in the trial batches, seven in eight come down the shaft the same way, at x 212.756 moving left; **each
  star from the top row comes in at a place of its own**, off the roof: with the blaster standing (219, 26) at x
  212.556 moving right, (221, 26) at 213.006, (223, 26) at 213.631, (225, 26) at 213.306 moving right; with it off
  seven other places, 212.506 to 214.006, and (235, 26) at 213.756. x turns every 33 updates and y every 42, so a
  star's state in the pen is a pair of phases (*inferred* from the two periods: 66 x 42 = 2,772 states in six
  families of 462 that time does not mix); the common entry reaches one family, a roof star whichever its place
  gives. **Corrected 2026-12-04, night** (`structure.md`, "The key, exactly"): time does mix them. The pen's right
  wall has a corner (column 215 is open at row 13) where a star at the wrong height loses one update of its
  sideways cycle; the shaft's family never meets it, states beside it are funnelled onto it or elsewhere, so a
  roof star's pen state is not the plain model's (2 px off for one seen). And the release is not one to one: the
  shaft's 462 phases come out under the pen in 424 ways. The game does all of this by itself in
  every run and trial; it matters for anything that writes or predicts a pen: the entry's update is not enough for
  the top row.) Journeys (`many_stars.md`): within a row's left half exactly 16
  updates less per tile to the right; on the right half sometimes 9 more (cause not found); stars hardly ever merge on
  the seesaw (32 stars: 29 distinct states at 12,233, three sharing a pen phase with another, and 28 at 30,000). (A star still on its way at
  12,233 comes down the shaft onto the arm when it gets there: "Late stars" under "All trials read together", seen
  from 12,256 to 12,880.)
- **The blaster "at the top".** The hidden block is at (227, 26); the coin blaster of column 227 stands on top of the
  column after start-up. *Seen* (`mp_A`, `more_stars.md`): a jump at x 227 in gap row 25 reveals the hidden block and
  the blaster is knocked off and gone (it flies off to the right and falls out of the level by 2,367). That frees the
  right half of the roof (`warp_codes.md`) and changes the machine: one more Goomba is fired at 12,325 ("The output
  machine"). Every full run keeps the blaster, except `ms100` and `ms100_twin`: their death log has it at 6,351
  (not noticed when they were made; it is why all 100 of their stars reached the pen).
- **Routes.** Mario comes to rest in row 17. *Seen*: releasing RIGHT and then walking left off x 217.6 drops him to
  row 15 at x 216.9; from there RIGHT along row 15 reaches the waiting spot (235.51, 14.0) (`wait.pad`, there by
  ~2,400; `three_stars.pad`, by ~3,420 with three stars out). **Climbing** (`star_power.md`, `more_stars.md`, *seen*):
  UP on a vine takes him up through the donuts, at 1 px an update. The vine at x 217 goes from row 15 through every
  donut of column 217 to row 25, and RIGHT + A jumps him off into any gap row, so **all six block rows can be
  reached**; walking off a row's left end drops him down column 216 to row 15. The vine at x 227 was climbed from
  row 15 through (227, 16). Standing on a donut drops him a row after 20 to 45 updates. Inputs of 50, 67 and 100
  stars were made this way (`more_stars.md`). The
  waiting spot is shut from above by a one-way wall and has hard blocks on both sides, so once there he cannot go
  back (from the object list). **The shaft on the right is a way up, not a way out** (*seen* 2026-12-04, `ow_right`,
  `ow_up`): vines lead from the bottom row's right end (x 234 and 235 in gap row 15) over x 236 and 237 (rows 16 to
  18) to a vine at x 238 that runs up to row 24, outside the room's right wall; at its top a one-way wall (x
  237..238, rows 24..25, its bar at x 237.0) lets him through to the left only. Put at the foot of the x 238 vine,
  Mario climbs to y 24.25 in 139 updates, LEFT takes him onto the place of the donut (237, 24) (which has dropped;
  he stands at (237.49, 24.0)), and LEFT + A hops him into gap row 25, where he walks on left. From gap row 25
  itself he cannot get out to the right (stopped at x 236.51). So the only way to the waiting spot is along row 15,
  and the shaft is **a second way from row 15 to row 25** (the first is the vine at x 217). Both of the maker's
  versions have it, with the same pieces; the live one adds the vine at x 234 that makes it easy to catch from row
  15. Its track pieces (x 238, rows 16 to 26) are the corridor springs' way out of the level after their hit, from
  12,233 on; before that nothing moves there.
- **If Mario is not in his cell, nothing happens:** in `wait1` he stayed in the star room, the icicle never fell and
  no Goomba was fired (the blasters were off screen).

## The output machine

- **Stars on the seesaw.** After 12,234 the stars are shut in x 212.49..215.51 over the seesaw's left arm (profile
  24; pivot (218.5, 3.5), 15 tiles wide). Each keeps moving at 1 px an update in x, turning every 49 updates (so its
  x is periodic with period 98 and never disturbed), and bounces on the arm about every 43 updates (34 to 47), landing
  at heights from 2.0 to 7.9: the arm swings widely. A landing depends on where the arm is, and the arm on everything
  standing or landing on the seesaw: that is the coupling between stars, and the chaos.
- **Stars can merge.** *Seen* in `stars3`: two stars with the same x phase and different y phases landed on the same
  update at 18,541 and were identical from then on. So the state loses information as it runs; two merged stars still
  weigh as two.
- **The Dry Bones** (from (215.5, 13)) falls onto the left arm with the stars and never leaves the pit (walls at x 212
  and 216, so its x is 212.375..215.625). **It does not walk, and where it is on the arm is a slow variable of the
  machine** (2026-12-04; `wp_dbK`: the seesaw and the Dry Bones dumped every update; `db_ratchet.py`). It rides the arm
  at a fixed distance r from the pivot, and r is its lever arm. It weighs 1 on every update, where a star weighs 2 on
  the one update of each landing: at r 3.0 to 6.3 the Dry Bones is worth the average torque of some 15 to 30 stars.
  r starts at 3.04 and moves in two ways (*seen*):
  - **the wall**: when the left arm swings up, the wall at 216 holds the Dry Bones at x 215.625 and it slides outward
    along the arm; it does not slide back (to r 4.16 for a swing to 39 degrees, 12,540 to 12,572 in `wp_dbK`);
  - **the lift** (object 11, top y 5.0): when the raised arm comes down while the lift is under the Dry Bones, the
    Dry Bones is left standing on the lift (off the seesaw's rider list: its weight is gone for about 100 updates),
    the lift carries it left at 0.5 px an update to the wall (x 212.375), and it is back on the arm at the far end,
    r 6.1 to 6.3 (12,808 to 12,908 in `wp_dbK`). **When that can happen** (`lift_db.py passes`, the four 32-star
    runs' seesaw dumps: 168 lift passes, four takings, all as the rule says but one near miss): the lift is at its
    right end (centre 213.5, so it reaches x 215.0) at 12,819 + 426 k. The Dry Bones (0.75 tile wide) is left on it
    when the left arm **comes down** through the height at which its feet are at the lift's top (an elevation of
    asin(1/r): 17 degrees at r 3.4, 15 at 3.8, 13 at 4.6) while the lift is still under it, which is within
    w = (sqrt(r^2 - 1) - 3.125) * 35.5 updates of the pass: never at r 3.04, 5 updates either side at r 3.4, 19 at
    3.8, 32 at 4.2, 48 at 4.6. So it takes two things: the wall first (a swing of the left arm to 35 degrees or more,
    for r 3.5), then a downswing that happens to fall on a lift pass. With many stars the left arm is usually up
    during a pass and comes down 60 to 100 updates after it (stars that land on the lift do not push the arm), which
    is outside the window: that is why the 32-star runs wait until 16,227 to 18,783 for it.

  It can come in again (zero stars, `cell1`: 6.14 at 15,000, 4.55 at 16,500; how was not looked at). When the steps
  come depends on how far the arm swings, so on the stars and the Goombas: with zero or three stars r is 4.6 by
  12,620; in `ms32` it is 3.26 from 12,801, 3.79 from 14,124, 4.59 by 18,000 and at the far end from 19,500 on; in
  `ms50` it creeps from 3.04 to 4.2 over the whole run; in `ms67` it stays at 3.3 to 3.7 and in `ms100` at 3.0 to 3.4.
- **Goombas.** Seven Goomba blasters ride a track (along the bottom from x ~200, then up and down column 216.5).
  A Goomba appears at (217.0, 6.05) (the first two at y 7.73 and 4.69); the gaps are 149 or 150 updates, 126 seventeen
  times, and they are **the same in both runs**: stars do not change when Goombas are fired. **The roof's coin
  blaster does** (2026-12-04): with it knocked off, one more Goomba appears at (217.0, 4.4) at 12,325, 24 updates after
  the first, and every later one is fired as before. *Seen* in every one of 220 trials with the blaster off (17
  Goombas reach the icicle's column by 14,850 against 16) and in `ms100` and `ms100_twin`, which had lost the blaster.
  What the blasters do (*seen* in `wp_tw_stand`, `wp_tw_kill`, every actor logged): a blaster's first shot comes 60
  updates after it comes on screen (flag 8 of the actor's +0x520), a later one 190 after the last try. Blaster 99
  comes on screen at 12,241 as the camera follows Mario down and fires at 12,301; blaster 98 comes on at 12,265, and
  its try at 12,325 is made when the roof blaster is dead and refused when it lives; its next try, at 12,515, is made
  either way. This is the reading of the blaster's shot function (main+0x11406f0) in Geitje's `smm2-decomp`
  (credits in the main README): a hold of 60 set again while the muzzle is off screen, an interval of 190 set again
  after every try, made or refused. It fits what is seen and was not checked against the binary.
  **What refuses the shot is the area's cap on loaded enemies and objects** (2026-12-05; `LOCK_CAP_OUT`, run `cap32`
  with `build/smm2_rrb7`; the check *read* in the 3.0.3 image, the counts *seen*). The game counts an area's live
  actors by category, and a spawner is refused while the category of what it makes is at its cap: the check is
  main+0xd88890 (its one exit main+0xd88a7c, w0 = 1 for "refused"), called from the shot at main+0x1140a60; the caps
  are at main+0x23c986c (1 for category 4; 100 for 5, 6, 7 and 9; 50 for 8, coins). A Goomba is category 5 (enemies
  and objects; a star is 6). This sub-area holds **exactly 100 of category 5 through the whole input phase** (placed
  objects load whatever the count, 101 and 102 for a few updates at start-up; only spawners are refused): 100 at
  12,233, 99 at 12,288 as a crushed cannon's remains go, 100 at 12,301 with the first Goomba, the try at 12,325
  refused at 100, 99 at 12,327 as the second cannon's remains go. **Two updates decide it**; with the roof blaster
  dead every count is one lower and the shot is made. After 12,327 the count never reaches 100 again (99 at the
  most, for the last time at 12,825; 39 at 29,920, as the corridor's springs leave one by one): of the 246 tries
  after 12,000 two are refused, this one and the tall blaster's last at 12,086. The tall blaster (serial 104) tries
  every 190 updates through the input phase and the cap refuses it every time; with the roof blaster dead and the
  count at 99 it still makes nothing (`wp_tw_kill`: no actor is born from it), so when the roof blaster is knocked
  off stays no input. So the cap explains the one effect known and is no handle: from the cell Mario can add no
  actor of that category. From the blaster to the
  icicle's column took 261 to 342 updates with zero stars (first Goomba 486), mostly 285 to 315.
- **The icicle** hangs at (232, 12..13) over the cloud block (232, 10); the four fixed icicles at (236..239, 10..11)
  hang over the exit conveyor (they do nothing to Goombas; they are there against Mario, see the chute below).
  It leaves its place 42 updates after each hit, lands on the cloud 21 updates later (it stops at y 10.92) and
  is back in its place 140 updates after leaving (the same actor; so two drops are at least 166 updates apart, and
  of the 120 Goombas that reach it in `cell1` at most 60 or 61 can be met by a drop). A landed icicle is harmless (*seen*: Goombas
  pass it untouched, and pass the same way when it is not there), so it can only kill while falling. A Goomba on
  the conveyor is at about (232.5, 9.6) under the cloud and comes up through it at x ~233 as it leaves the column, so
  the two overlap for a moment at best. The condition was not pinned down at first; `timeline.py` uses "Goomba reaches x 232.5" against "icicle at the cloud's top", which is only near.
  **Pinned down since** (`star_effects.md`): a kill gives the Goomba a defeated hop (velocity (0.0938, 0.2285) tile
  per update) at x ~233.2..233.3 on the last or second-last update of the fall, after which it falls through the
  floor. It does not call the enemy death function, so `LOCK_DIE_OUT` does not log it; `star_effects.py kills`
  finds it in the live log. Offsets 14 and 15 (Goomba at x 232.5 minus icicle leaving) killed every time, 16 in 2 of
  5, 13 and 17 never.
- **Mario's cell.** He stands on a conveyor (row 0, x 233..236) between two coin blasters (x 234.5 and 236.5, five
  tiles tall; column 233 beside the left one is empty up to a hard block at row 6). The
  blasters ride the conveyor too: at a hit they shift one tile left and back over 28 updates, and Mario goes with
  them (x 235.506 -> 234.494 by the hit + 16, back by + 32). He has 0.012 tile of play between them.
- **The chute, and where the Goombas cross it** (2026-12-03; the object list, screenshots of `cell1` at
  12,236..12,772, the logs of `cell1`, `d_left12320` and `p_fall_left`). The chute is column 235 and exactly Mario's
  width (he is 0.988 tile wide; his x is 235.4937..235.5063 all the way down). Its walls, from the top: rows 12..13
  hard blocks (x 234) and spike traps (x 236); **rows 10..11 a one-way wall on the left, through which the Goombas
  come, and on the right the opening onto the exit conveyor** (x 236..239, row 9), filled by four fixed icicles
  (x 236..239, rows 10..11) and a bumper (a disc of about 2.75 tiles around (237.5, 10.5)); row 9 a brick and the
  conveyor's end; rows 6..8 bricks and spike traps; at (235, 8) a P-block, solid only after the P-switch; at y ~3 the
  one-way wall that is the cell's ceiling.
  - Mario falls from 12,235, at 0.25 tile an update from 12,246: feet at y 11 at 12,251, y 10 at 12,255, landing
    12,291. Holding LEFT and Y through the whole fall moved him not at all (`p_fall_left`, `fall_left.pad`: x
    235.4937 on every update), so the one-way wall's bar is flush with the chute: no ledge at the crossing.
  - The Goombas cross the chute in the air at y 11.0..10.7 (off x 234.94 onto the exit conveyor), the first at
    12,797..12,810, then one about every 146 updates, and leave over the right edge 48 updates later.
  - The big Muncher waits in a loop of about 240 updates around (237.5..239.1, 3.6..7.1) until the hit at 12,754,
    then comes over: its left edge reaches the chute at about 12,778, it is centred on the chute at (235.5, 7.4) at
    12,822 and over the cell from 12,895. So the chute is open only until about 12,778, 19 updates before the first
    Goomba crosses it.
  - So Mario's path and the Goombas' meet in one tile, the chute at rows 10..11; he is there for 8 updates of free
    fall, 550 updates before the first Goomba, and the one place to stand beside it is shut by the bumper and the
    icicles.
  - **An invincible Mario** (`star_power.md`, 2026-12-03, *seen*). A star he touches himself makes him invincible
    for 659 updates (a counter at Mario + 0x27d4). Touched at 11,966 on the vine at x 227, it lasts to 12,624: he
    lands in the cell invincible, and nothing happens. The two blasters are not hurt (they are solids he can only
    abut; both live to the end, and the run is bit for bit `cell1`). With RIGHT held from the opening he gets onto
    something at y 10.0 in the chute's right opening for three updates, the bumper there throws him back twice, and
    he lands 23 updates late (12,314). **The star cannot be brought to the Goombas**: the chute holds him for those
    23 updates only, 550 before the first Goomba crosses it; if he stays up and falls at the next opening instead
    (12,754; at the crossing about 12,771..12,775), no Goomba has been fired at all, because the blasters are off
    screen while he is up (`d_up12228`); and a star would have to be touched after about 12,140 to last that long,
    while the route used needs 160 updates from the touch to the waiting spot. There is no second star: the waiting
    spot is shut, and stars never come near the chute. So star kills are none, where sixty are needed.
  - **When he lands is an input to the first Goombas** (same runs). Landing 23 updates late (12,314) changed the
    firing: Goombas at 12,301, 12,344, 12,534, 12,635, 12,785 instead of 12,301, 12,515, 12,635, 12,785, 12,934 (one
    more Goomba, 43 updates behind the first; the later firings are the same updates, one index on). The blasters
    fire only while on screen, and the camera follows him down. It acts once, at the start; without a star the
    spike traps and icicles beside the chute leave no way to be late.
- **The icicle's trigger** (*seen* in four runs): it leaves its place **26 updates after Mario's x first goes below
  234.5**, which is two tiles from its middle. Standing, the conveyor carries him to the left blaster (234.494) and
  that happens at the hit + 16. At 234.506 it does not trigger. At the top of a shift the two blasters leave him
  234.494 to 234.506, so the line is the middle of his play: whatever he does in the cell, he can cross it only
  within an update or two of the hit + 16 (*reasoning* from those numbers). **It needs him below it** (2026-12-05,
  from the live logs of `cell1`, `wait1`, `f218` and `sc_S1`, 1,800 to 12,300): in `cell1` he walks gap row 15
  through its two-tile range (x 230.5 at 2,322, 234.45 at 2,364) and steps down to the waiting spot, and the
  icicle, live and in place the whole time, never moves. So it cannot be tripped from the star room, and below it
  only the cell reaches its range.
- **Mario's own input in the output phase** (`cell_inputs.md`, 2026-12-03; none of it changes a Goomba or the Dry
  Bones, *seen* to the end of the run):
  - **Holding LEFT makes a drop one update late, and he can choose it drop by drop.** Holding LEFT his x cycles with
    period 6 (235.5000, 235.5000, 235.5063, 235.4937, 235.5063, 235.5063); the drop is on time only if the hit falls
    on the 235.5063 after the two 235.5000, else he reaches 234.494 one update later. Each shift restarts the cycle
    at the hit + 32. So: no LEFT, on time; LEFT from the hit - (6k + 1..5), one late (tested on drops 2 to 5,
    `left_select.pad`). With LEFT held throughout, a drop is on time exactly when (this hit - the last) is a multiple
    of 6: drops 3, 4, 6, 13, 34, 38, 51, 52, 59 (`left_hold.pad`). This is the maker's "holding left against the
    blaster".
  - RIGHT, DOWN, LEFT and RIGHT alternating, LEFT pressed after the hit: no change. Nothing gives "one early".
  - **A jump is only possible at drop 1.** A big Muncher on a track (profile 68) comes down the cell's shaft and from
    about 12,895 to the end patrols at y 2.5 right over the cell (its middle x 234.5..236.5, turning every 42
    updates: period 84, not 168 as first written); a jump under it kills Mario.
    At drop 1 one update of A at script position 12,747 or 12,748 gives one late, 12,749 two late, 12,750 to 12,753
    no drop at all (he is pushed only to 234.506).

## Measurements

`python3 -I levels/RRB-LMG-Q4G/timeline.py <run> [-v]` (with `.venv/bin/python`) lists a run's stars, switch hits,
Goombas, deaths and, for each drop, the nearest Goomba passings as offsets in updates.

| Run | Stars | Goombas | Kills | Nearest passing to each drop (timeline.py's approximate measure) |
|---|---|---|---|---|
| `cell1` | 0 | 122 | 1 (drop 17; first read as 0 from `die.txt`, see `star_effects.md`) | spread fairly evenly over -30..+30 and beyond |
| `stars3` | 3 (released 2,034, 2,258, 2,258) | 122 | 0 | the same picture, different values |

Between the two runs each Goomba's passing time moved by 14 updates on average (-41 to +49; 2 of 120 unchanged),
already for the first few Goombas. There are two Goombas for every drop; in these runs it is usually every other
one that is near a drop.

## Working the check backwards

From the two full runs' logs (`.venv/bin/python -I levels/RRB-LMG-Q4G/stages.py <run> [<run2>]`), 2026-12-02. No
new runs. The owner's two ideas: simulate backwards from "clear" to intermediate states, and the seesaw's angle as
the bottleneck.

**A Goomba's trip has one stage that varies.** Updates taken, 120 Goombas a run:

| Stage | Zero stars | Three stars |
|---|---|---|
| fired -> x 219 (bounce off the note block) | 23 (118 of 120) | 23 (118 of 120) |
| **x 219 -> 225 (the seesaw's right arm and the slope after it, "the stretch")** | **143..235, mean 182, sd 14.6** | **159..236, mean 178, sd 12.5** |
| x 225 -> 227 (flat) | 53 (116 of 120; 51..61) | 53 (116 of 120) |
| x 227 -> 232.5 (the diagonal conveyor) | 42 (all) | 42 (all) |

So the check goes backwards for free as far as x 225: **a kill at drop i is the statement "the target Goomba reaches
x 225 at one given update"**, 95 updates before it reaches the icicle's column, and since it reaches x 219 at a
fixed time too, "the target Goomba takes exactly T_i updates over the stretch".

**The target is every second Goomba.** For each drop exactly one Goomba can be in time: the odd ones in firing order
counted from 0 (1, 3, 5, .. 119). (For drop 1 Goomba 0 is possible too: it is late off the note block and passed 29
and 34 updates before the icicle in the two runs.) The even ones are not checked; they are loads on the seesaw.

**The 60 required stretch times** T_1..T_60, for the Goomba at x 232.5 fifteen updates after the icicle leaves (a
kill; T_i - 1, offset 14, kills too, and T_i + 1, offset 16, only with the right sub-update position; measured in
`star_effects.md`. Until 2026-12-02 this list assumed twenty updates and every value was 5 higher):
178, 161, 198, 199, 162, 199, 193, 155, 214, 174, 176, 195, 190, 178, 196, 160, 175, 208, 183, 195, 175, 198, 178,
201, 207, 184, 170, 230, 184, 159, 198, 186, 168, 193, 189, 174, 194, 189, 183, 178, 200, 173, 165, 210, 171, 176,
195, 185, 172, 210, 181, 164, 212, 182, 169, 192, 196, 192, 199, 191. Mean 186, sd 15.6: the same spread as the
stretch times of any run, as expected of a lock made by recording an arbitrary input (but not unrelated numbers:
"The lift's period in the stored times" below). What the target Goombas took
instead, minus these: mean +3, sd 18 (zero stars); mean -8, sd 21 (three stars). The fixed stages are not fixed for
every Goomba, so a stretch can be one off: of 9 different kills, 8 had T_i or T_i - 1 (or T_i + 1 at offset 16),
one had T_i - 2 at offset 14.

**The kill's timing** (`star_effects.md`, seven full runs). The first reading of these two runs ("none died, so the
offset is 14 or 21") was wrong: it took `die.txt` for the kills, and an icicle kill does not reach the death hook.
`cell1` had one kill, at offset 15. Over seven runs offsets 14 and 15 killed every time (11 of 11), 16 in 2 of 5
(decided by the Goomba's position within its 2.35 px step, to 0.08 px), 13 and 17 never; every offset from -10 to
40 occurred.

**The seesaw's angle**, estimated from the Dry Bones standing on the left arm (the line from the pivot's top
(218.5, 4.0) through it; checked against 663 star landings, which put that line at y 4.01 at the pivot):

- It swings between about -47 and 0 degrees (right arm down), up to 1.5 degrees an update, and its strongest period
  is **293 updates: two Goomba intervals**. The seesaw is driven mainly by the Goombas and the Dry Bones, which
  is why the lock uses every second Goomba.
- **Stars are a small push that grows.** Mean difference in angle between the zero-star and three-star runs, by
  time after the release at 12,234: about 0.1 degree for the first 290 updates (the stars were landing on the arm
  from 12,277 on), 4.7 at 12,520..12,619, 8 to 9 at 12,720..12,919, and from then on 6 to 26, as far apart as two
  unrelated histories (the angle's own sd is 10 to 13). So three stars by themselves barely move the arm; the
  difference appears once the first Goomba is on it and is amplified from there.

**The seesaw exactly** (`seesaw.md`, the same day: its update read in the binary and replayed bit for bit against
memory dumps of 1,721 updates of a zero-star and a three-star run):

- Its state is **two numbers**, an angle (32-bit binary angle, clamped at +-45 degrees with a bounce of half the
  speed) and a speed (float, capped). Nothing random.
- Each update it sums weight x lever arm over what stands on it (Goomba 2, Dry Bones 1, star 2; the distance from the
  pivot counts). The acceleration is 0 for a sum under 15, **+-0.0015 by sign alone for a sum from 15 to 129.6**, and
  proportional only above that. An arm resting on the slope under it is braked to a stop.
- **A star counts for one update per landing, and only when it lands on the arm** (not on the ground under it): a
  torque of about -110 to -170. That changes that update's acceleration by 0.0004 to 0.003 depending on what else is
  on the seesaw (most when a Goomba on the right arm had the upper hand: the sign flips). The change in speed stays.
  So a star is a train of small kicks whose size is set by thresholds, not a steady weight.
- The true angle in 12,230..13,950 runs from -45 to +34 degrees; the Dry-Bones estimate above is right in sign and
  1.3 degrees off on average, and its range is too narrow on the positive side.
- Not yet read: the test for a rider being held up by something else (it decides when the arm rests), and how the
  arm carries its riders.

**The lock's 60 times against the runs** (2026-12-03; `stages.py`, `many_stars.py goombas`). The required stretch
times have mean 186, sd 15.6 and lag-1 correlation -0.36, and the first target (Goomba 1) must take 178. The seven
runs with 0 to 3 stars have sd 10 to 14, lag-1 +0.17 to +0.46, Goomba 1 at 233 to 238 and Goomba 0 at 216 to 222 (it
passes 24 to 30 updates before drop 1). The four 32-star runs have sd 15 to 18, lag-1 -0.24 to -0.40, Goomba 1 at
178, 178, 182 and 191; two of them kill at drop 1. So the stored times come from a run with many stars. (With 32
stars the stage 225 -> 227 is 53 updates for only half the Goombas, 48 to 62 for the rest: the required "stretch"
is then the time from x 219 to x 227 less 53, and the table above is exact only as arrival times at x 232.5.)

**The lift's period in the stored times** (2026-12-03; `lift_pattern.py`, from the same runs). The 60 required
times are not unrelated numbers. They go up and down with a period of a little over three drops, and that is the
**lift** under the seesaw's left arm (course object 11; centre x 207.5..213.5, 213 updates each way, **period 426**),
seen every two Goombas (292.2 updates), which makes 3.18 drops:

| Sequence (targets) | Best period | Sine of period 426: amplitude | phase | explains (two harmonics) | left sd |
|---|---|---|---|---|---|
| required | 428.5 | 13.9 | -60 deg | 40% (57%) | 12.1 (10.2) of 15.6 |
| `ms32` | 427 (all Goombas) | 16.6 | -59 | 40% (57%) | 14.5 (12.2) of 18.6 |
| `ms32_no222`, `ms32c`, `ms32c_late` | 427..428 | 13.1, 13.8, 14.2 | -70, -81, -72 | 26..40% | 12.4..15.7 |
| `ms16`, `ms16_late`, `ms16_late234b` | none clear | 2.8, 10.8, 1.6 | | 0..25% | 13..18 |
| `cell1`, `f218` (0 and 1 star) | 292 | 0.5, 2.7 | | 0..4% | 10 |

- With the targets alone 426, ~925 and ~173 fit equally (one sample every 292 updates); all 122 Goombas of a
  32-star run settle it: 427..428, with its image at 222.
- The cause (*inferred* from `cell_inputs.md` item 4): a star that comes down on the lift does not push the arm,
  14 to 16% of landings with many stars. So for part of every 426 updates the left arm gets fewer pushes, the more
  so the more stars there are. With few stars there is nothing to take away.
- **The stored times therefore follow the 32-star runs, not only their statistics.** Targets against the required
  times: correlation +0.69 (`ms32`), +0.54, +0.45, +0.54 (the other three), +0.69 for the mean of the four; -0.14
  to +0.19 for every run with 0 to 16 stars. The same amplitude and the same phase as `ms32`.
- What it gives: the maker's run was in this regime (about 32 stars or more, enough for the lift to show), and in
  the right regime about half of the spread of a required time is known beforehand. What it does not give: the
  other half (sd 10 to 12) is the chaos, different in every run (two 32-star runs differ by sd 16 to 17), and a
  kill needs the time to one or two updates. By chance a drop then kills once in 9 or 10 instead of once in 12:
  10^-57 instead of 10^-64.

**What follows for an attack**

- Simulating backwards from "clear" works along the Goomba's trip and stops at the arm: it turns the 60 kills into
  60 stretch times. It does not go on backwards through the stars: "clear" says nothing of where the stars are at the
  end (later measured: stars hardly ever merge, so each whole state has close to one past, but "clear" names no
  whole state; see the reverse tree below).
- A split in time has no small middle: every star is in play from the first update, so the state halfway through is
  as large as the input.
- The split the machine does offer is **across the angle**. Stars reach the Goombas only through it: one side is
  "which angle histories give the 60 stretch times" (seesaw, Goombas and Dry Bones, no stars), the other "which
  angle histories stars can make". Given an angle history, each star's bouncing can be computed by itself, and its x
  motion is known for the whole run, so the pushes a star gives arrive at known places on the arm.
- Because stars are small pushes, their effects on the first few stretch times may add up (to be measured). If they
  do, choosing stars for the early drops is a sum-to-target problem, which can be split in two over the stars. It
  cannot reach far: once the difference has grown (some 600 to 1,000 updates, two to four drops) the response is no
  longer small.

**The reverse tree, level by level** (owner's question, 2026-12-03: work backwards from the solution and split
wherever a required state has more than one prior state; `reverse_tree.py`, from the twelve full runs with a seesaw
dump, no new runs):

| Level | Going back from | Prior states |
|---|---|---|
| 1 | clear | one: all 60 drops kill (60 drops, 60 needed, no other way to kill) |
| 2 | a kill at drop i | the target Goomba (forced: the odd one) at x 232.5 at one of 2 updates, sometimes 3 (one more with LEFT) |
| 3 | that arrival | the stretch time T_i, to the same 2 to 4 values (the other stages are fixed) |
| 4 | the stretch time | **about one in 12 of all seesaw histories over the crossing's ~180 updates** (below) |
| 5 | a seesaw history | the star landings in it: each update the arm's speed stood, moved by 0.0015 either way, or (a large load) by more, and a landing counts in one update; 89 landings on the arm in a crossing with 16 or 32 stars (20 to 167), 7 with 1 to 3 |
| 6 | the landings | each star back to its pen phase: here the machine is nearly one to one (stars hardly merge), but this level is never reached with a small set |

Levels 1 to 3 are narrow and are not really a tree (60 independent small choices); they are the 60 required times,
already in use. **Level 4 is where it opens, and it opens all the way**: one number is asked of a history. Measured
over 847 crossings with 16 or 32 stars (605 with 1 to 3): crossings that took the same stretch (to one update) still
had the arm's angle at entry spread over 30 degrees (sd 8.0 against 12.4 over all crossings: a third narrower), its
speed at entry as spread as ever (96%), and the angle 40, 80 and 120 updates later at 78 to 92% of the full spread.
The other way round, the seesaw's two numbers at entry give the stretch within one update for 15% of crossings (45%
with 1 to 3 stars), and with the angle at three later updates added for 25% (59%); nearest-neighbour estimates from
these crossings, so the true dependence may be somewhat tighter. So a required stretch time marks no small set of
seesaw states to go on from; it removes a few bits from a large space, the same few bits a forward trial tests.

By count: the end condition fixes about 213 bits (234 without LEFT); the state it is a condition on (32 stars each
with a position and a velocity, and the seesaw) holds far more, and the legal starts (stars in the pen, 462 phases
each) are 166 bits of it for 32 stars. Forwards one enumerates 166 bits and tests 213. Backwards one enumerates the
state less 213 bits and tests it against "every star was in the pen at 12,233", which is the state less 166 bits: the
same test for one solution, over a set larger by the whole unused state. A reverse tree is thin when the thing
required is a whole state and the machine is one to one; here the machine is close to one to one (level 6) but the
requirement is 3.6 bits a drop. Meeting in the middle needs a small middle or two halves of the input that act
apart; the middle is every star (above) and star effects do not add.

**To learn in the game before any simulator** (each a run of about 2.5 minutes to update ~14,000, or a dump):

1. (Done 2026-12-02, `seesaw.md`.) The seesaw's own state each update (`LOCK_TRIAL_DUMP` or a memory trace of profile 24): how many numbers the
   bottleneck is, whether the angle is quantised or clamped, and what one star landing does to it.
2. (Done, `seesaw.md`; the blocked ray and the riders' carrying are left.) Its update function, read in the binary: the law from loads to angle, and each actor's weight.
3. (Done, `star_effects.md`.) Whether star effects add: no; the angle only for some 60 updates after the first
   landing, the stretch times not even for the first two Goombas beyond 1 to 6 updates.
4. (Done, same.) How fast two inputs separate that differ by one star's phase: 1 degree after about 350 updates,
   10 after 700; the first target's stretch moved 1 to 3 updates.
5. (Done, same.) The kill's offset: 14 or 15, sometimes 16.

## The random generator

`rng.bin` of `cell1`: the gameplay generator is called about three times every update from one site (main+0x1140980,
from the start of the course, not looked at), and **each Goomba draws three numbers when it is created**
(main+0x128712c, 0x1287184, 0x12871ac: the enemy create, as for the Bob-ombs of 3V8-C74-BMF, where they set fields
+0x5f4 and +0x5f8 and did not touch the motion) plus one from a second generator. Two more sites draw now and then
(main+0x13b3fd0, 59 times after 12,956; main+0x13b40e0). Not checked: that none of this reaches a Goomba's walk. The
maker cleared it on a console and the listing says nothing of luck, so it should not; a simulator has to confirm it.

**Seeds** (`cell_inputs.md`, 2026-12-03): with `SMM2_SEED` 5 and 99 every Goomba, the Dry Bones, the icicle and Mario
are bit for bit as with 4, over 12,200..14,592. But the seed does not reach the gameplay generator in this build (its
calls are the same under every seed, from its first at update 1,810); it changes the Goombas' second generator and
the start-up sites, and those do not matter.

**The gameplay generator's values do not reach the machine** (2026-12-05). `LOCK_RNG_KICK=1900:1` advances the
area's gameplay generator by one draw before update 1,900 (run `kick32` against `cap32`: the 32-star pad, the roof
blaster standing, `build/smm2_rrb7`; the hook logs the state it moved), so every draw after that is another number.
Every logged field of every live actor (place, speed, the word at +0x520) is the same on every update from 12,200
to 14,976. So neither a console's seed nor anything that shifts the generator's draws changes the lock.

**When Mario starts is no input either** (2026-12-05; `dly60`, `dly61`: the three-star pad with 60 and 61 more idle
updates before RIGHT, against `stars3`). Every live actor's place and speed and Mario's place are the reference's
shifted by exactly 60 and 61, on all 12,001 updates from 1,900 to 13,900 (the star room with its springs and three
stars' journeys, the release, the machine's first 1,650 updates). The sub-area has no clock but its own, which
starts when he comes out of the pipe; a late start only costs timer, and the level leaves about 200 updates of it.

## How hard is it

- **By chance.** A drop kills when a Goomba reaches x 232.5 at offset 14 or 15 from the icicle's leaving (16 in
  about two cases of five). Counted in the logs: 13 kills in 420 drops with 0 to 3 stars (1 in 32), 28 in 420 with
  16 or 32 stars (1 in 15), 15 in 240 with 50 to 100 stars (1 in 16, `more_stars.md`). With LEFT chosen per drop the window is offsets 14 to 16 and part of 17: 34 of those 420
  drops had a Goomba at 14 to 16 (1 in 12.4), so about 1 in 11 to 12. Sixty in a row: 10^-71 without LEFT, about
  10^-64 with it. (The video's guess was 1 in 20, 10^-78; 3V8-C74-BMF is about 10^-9.)
- **The input.** Multisets of N phases out of 462: 10^29 for 16 stars, 10^50 for 32, 10^59 for 40, 10^70 for 50,
  10^113 for 100. The check is worth about 213 bits with LEFT (234 without); an input of up to about 45 stars holds
  fewer bits than that. So if the maker used fewer than about 45 stars his input is, by count, the only one that
  clears; other solutions are to be expected only among inputs of 50 to 100 stars timed to the update.
- **A search that stops at the first missed drop** matches the first k drops once in about 12^k trials. At 10^5
  trials a second (a guess for a GPU simulator of the output phase) that is 9 drops in a day and 11 in a year; at
  10^6, 10 and 12. Sixty is out of reach by fifty orders of magnitude.
- **The most kills in one run**, by blind trials: about 19 of 60 in 10^6 trials, 23 in 10^9, 26 in 10^12. A record,
  not a clear, and chaos gives nothing to climb on from there.

## Attack strategy

Worked out 2026-12-02/03, looking for something cleverer than brute force, in the
game and from the binary, without a simulator. **Every line that attacks the lock itself was followed to a
measurement, and each one fails (the table). What is left attacks its maker: he entered his code by hand, in a way
that fixes its form, and guesses of that form can be tested in the game itself ("The line that is left"). No attack
that clears this level is known yet.**

**What was tried, and why it fails**

| Line | What was found |
|---|---|
| Work backwards from "clear" (owner's idea) | Works along the Goomba's trip: the 60 kills become 60 arrival times, one per odd Goomba, exact to an update. It stops at the seesaw's arm: "clear" says nothing about the stars. As a reverse tree ("The reverse tree, level by level"): three narrow levels, then one required stretch time leaves about one in 12 of all seesaw histories, with the arm's angle at entry still spread over 30 degrees (measured, `reverse_tree.py`). |
| Split at the seesaw's angle (owner's idea) | The seesaw's own state is two numbers and its law is known exactly (`seesaw.md`), but every star carries its own state past it (when and how high it last landed), so the state at any time is as large as the input. Star effects do not add, even for the first two Goombas (`star_effects.md`), so there is no sum-to-target problem to split. |
| A tamer regime with many stars | Measured with 16 and 32 stars (`many_stars.md`) and with 50, 67 and 100 (`more_stars.md`): one-star differences grow as fast or faster at every count. With 32 stars the seesaw swings about level; with 100 its left arm is down (above +20 degrees) on 54 to 57% of updates, but in some 80 separate spells: it is never held, and a clean one-star twin of the 100-star input is 10 degrees away 296 updates after the first difference. |
| Fix the early drops first, the later ones after | Needs an input that acts late, or changes small enough to show only late. There is none: every star is on the seesaw from 12,234, the first difference of a one-star change shows within 40 to 260 updates and is at full size within about 1,000 (three drops), and Mario's later input does not reach the Goombas. A star released late arrives by about 13,100 at the latest (journeys of up to 860 updates were seen). |
| The state forgetting its past | Stars hardly merge (one merge in 17,800 updates among 32); the seesaw rests on under 1% of updates and two inputs share its exact state on about 1%, with the stars still different. |
| Mario's input in the cell | One update late per drop, by choice (`cell_inputs.md`): the window goes from two updates to three. 10^-71 becomes 10^-64. |
| A second way to kill, or a way round | None. The only switch-linked blocks are the four known ones, none on the Goombas' path. Staying up at 12,233 (a jump over the 16 updates the red block is gone): no Goomba is fired and no icicle drops, and falling at the next hit lands him on the Muncher in the shaft (dead). Left of gap row 15 is the screen's edge, the pen is never on screen. The donuts in the star room's floor lead nowhere or onto a spike. The exit chamber is closed from the Goombas' side. An invincible Mario (a Super Star taken for himself, `star_power.md`) changes nothing: the blasters of his cell are not hurt, the star runs out before the first drop, and the opening on the chute's right has a bumper that throws him back. |
| The maker's own input from outside | No footage, no hints; nothing in the community's chat, on the web, in the course file, in the level's text or in his other uploads; his deleted first upload of this level is an earlier design with its own stored times ("Where else it was looked for", "The deleted first upload"). |
| Luck in the random generator | The output is the same under three seeds (with the caveat under "The random generator"). |

**The line that is left: guess the maker's code** (second pass, 2026-12-03; `spring_codes.md`)

The lock cannot be gone around and no other input will do (one in 10^64), so a clear needs the maker's own input, or
one that puts the same stars into the same pen states. That input was made by a person, by hand, on a console.

- **Its form.** The video made with his help says "The code is entered via these springs. Whenever the springs cycle
  up they bonk Mario's head against the question block above him", and counts the input as one block per spring
  cycle. The seven long springs are one slanted line that comes up through every gap row once in 256 updates ("The
  input: the star room"), so a code is **a list of standing places, one per pass of the line**: where Mario stands
  decides which block is hit, and the spring, not his thumb, decides when. It is the only kind of input a person
  can repeat to the update, and he had to repeat his: he placed 60 springs to it, twice over, and cleared the live
  version's upload check at the first try (the first version's at the third).
- **Which places.** Only a block right over a spring has a standing zone a person hits every time (12 px). The
  blocks between springs have two zones of 3 px and a dead middle, and two blocks at once need him within 2 px of a
  boundary ("What a pass releases"). So a hand-entered code very likely uses the **spring columns** only: 219, 221,
  223, 225, 229, 231, 233 in each of the six rows (42 blocks), perhaps 235 in the four upper rows (the eighth
  spring, with its own period of 170), and (218, 18), which the walking entry releases by itself at the first pass.
- **Its length.** A pass reaches Mario once (the line crosses a row in 37 updates, faster than he walks), so a code
  holds at most one standing place a pass: 40 passes before the pen opens (the star of row 17's pass k appears at
  2,034 + 256 k), the last two to four too late for the pen. The stored times' statistics say 32 to 50 stars
  ("State"), and two rows of spring columns are only 15. So he very likely used **nearly every pass and at least
  five rows**. (Corrected the same evening by the count read from the first drops, below: about 26 to 33 stars in the
  pen, so four or five rows and not every pass, or some stars lost on the way.) (*Inferred*: he lengthened the entry time from 180 to 200 seconds between his uploads, five more
  passes, because the code he wanted did not fit.)
- **The entry is his choice too** ("A run, in order"): walking, Mario lands in row 17 and is bonked into (218, 18)
  at the first pass unless he steps away; running, he lands in row 19, 180 updates earlier. The walking entry is the
  robust one (the scroll decides it to the update); the running one depends on when he started to run.
- **How many there are.** Within a row any spring column can follow any other in one pass, so the orders are free:
  7! for a row, more than 10^18 for five. A code drawn at random from those cannot be found, in the game or on any
  simulator. But one that a person enters from memory, a step every four seconds for three minutes, again and again
  without a slip, is likely a pattern: the rows in order, each swept one way. And nobody could try even a hundred
  codes against this lock by hand, at eight minutes a try, so he had no reason to make the pattern obscure. *This
  is the bet; nothing measured supports or excludes it.*
- **A guess is tested by running it.** A wrong code passes the first three drops (to update 13,400) once in about
  1,500 (the target Goomba at offset 14 to 17 at each drop, LEFT allowed); a right one passes all sixty, and is by
  its nature a code a person can enter, which is what a solution has to be here. Mario's other movements do not
  reach the output (`sp_late1` against `cell1`: a different route through the room, the same output bit for bit),
  so only the standing places matter, and what the route does to the stars on the way (a star he touches is lost).
- **The tools so far** (`spring_code.py`): a compiler from a list of standing places to a pad, exact for rows 15
  and 17 (its walking model matches the game to 0.01 px), and a checker of a run against its code. **S1** (all 16
  blocks of row 18 left to right, a block a pass, then all of row 16, then the waiting spot) ran exactly as written
  (`sc_S1`): 32 blocks, each alone and at the predicted update, 32 stars in the pen with 32 distinct phases. It
  does not clear: the target Goombas of drops 1 to 3 came at offsets 27, 31 and -12. S1 needs the 3 px zones of
  the blocks between springs, so it is a test of the tools more than a likely code.
  **S2b** (the spring columns only, rows 18 and 16, 14 blocks; the first pass stepped away from) also ran as written
  (`sc_S2b`) and does not clear either: offsets -31, 51 and 33 at drops 1 to 3. It has too few stars anyway.
- **Any code can now be tested, exactly and fast** (third pass, 2026-12-03 evening; `warp_codes.md`,
  `warp_code.py`). Mario is *placed* under each block (`LOCK_WARPS`) instead of walked there, which gives bit for bit
  what walking gives (`wp_S2b` against `sc_S2b`: stars, pen phases, every Goomba record), so the upper rows need no
  route: all six rows' release times are measured, and standing anywhere within 0.3 tile of a block's middle gives
  the same star. Codes run as trials from one fork of the game at update 1,980 (`LOCK_TRIAL_WARPS`), scored in the
  hook by crossing events: **15 to 25 seconds a code per job, three jobs at once** (measured: 309 codes to the
  third drop in 42 minutes; eight drops cost 13% more), against 2.5 minutes for a plain run. That is 5,000 to
  15,000 codes a day on this Mac beside the other level's watcher. Not possible in a trial: pad input, so the
  blaster kill has to be in the base run (before the fork) and LEFT in the cell is allowed for in the scoring
  (a drop passes at offsets 14 to 17).
- **The coin blaster on the roof is one more yes/no in his code, and it acts on the machine itself**
  (`warp_codes.md`; 2026-12-04). It walls the roof in two (stars from the right half of the top row never reach the
  pen unless Mario knocks it off: his "you can also kill a blaster at the top"), and with it gone **one more Goomba
  is fired, at 12,325** ("The output machine"). Twenty codes with no roof star, which put the very same stars into
  the pen either way, show what that Goomba alone does (`tr_tier1C` against `tr_blaster_auto` and
  `tr_blaster_noauto`; 28 or 29 stars): with the blaster standing drop 1's target comes at +14 to +26 in 16 of the
  20; with it off in none (the nearest Goomba is at -14 to -28 in 11 and at +34 to +54 in 9). Plain runs of one pair
  give the trial loop's numbers exactly (`wp_tw_stand` +15 kill, +34, -10; `wp_tw_kill` -24, +33, -6), so the trial
  loop is exact for blaster-off codes too.
- **Tier 1, the plainest codes, is run and fails** (`tr_tier1A`): 320 codes, spring columns only, a block at every
  pass, the rows in order (top-down or bottom-up, five or six rows), every row swept the same way or alternately
  (left to right, right to left, outwards from or inwards to the ladder), with and without the entry's own star,
  first pass 1 or 2, with and without a pass left out at each change of row; the blaster left standing. **None
  passes three drops**; 17 pass two. Per drop, 84, 53 and 10 of the 320 are in the window.
- **The first two drops count his stars** (`tr_tier1A`; `tier_fit.py`). Codes in the window (offset 14 to 17) at
  each of the first three drops, by the number of stars the code put into the pen, and the median offset at drop 1:

  | Stars in the pen | 21 or fewer | 22 to 25 | 26, 27 | 28 | 29 | 30 | 31 | 32 | 33 | 34 | 35 or more |
  |---|---|---|---|---|---|---|---|---|---|---|---|
  | Codes | 90 | 60 | 20 | 10 | 22 | 34 | 29 | 65 | 70 | 26 | 74 |
  | Drop 1 in the window | 0 | 8 | 10 | 9 | 13 | 20 | 12 | 18 | 16 | 4 | 1 |
  | Drop 2 in the window | 3 | 6 | 3 | 0 | 2 | 9 | 8 | 17 | 14 | 2 | 1 |
  | Median offset at drop 1 | +42 to +54 | +44 to +52 | +17 | +15 | +16 | +16 | +19 | +24 | +26 | +26 | +29 |

  (29 stars and more from `tr_tier1A`; 28 and fewer from `tr_nscan`, the same codes cut short after 14 to 27 places.)

  The first target Goomba comes about 3 updates later for every star more, whatever the order of the code (top-down
  and bottom-up give the same numbers; a straight-line fit on the star count takes the spread at drop 1 from 6.9 to
  5.9 updates, and the stars' pen phases in 6 or 11 bins add nothing). **With 35 stars or more a code passes drop 1
  once in 74; with 29 or 30, six times in ten.** Drop 2 is best at 30 to 33 stars (a quarter of the codes). So the
  early drops are not chaotic yet: they read a coarse number off the input, and the maker's code passes them. His
  code very likely put **about 29 to 33 stars into the pen**, not 36 or more: five rows of spring columns with a few
  stars lost (three on the roof behind the blaster), not every pass of the 200 seconds. This is sharper than the
  "32 to 50" read from the statistics of the stored times ("State"), and it is evidence of a new kind: sixty stored
  times are sixty samples of what his kind of code does, and coarse features of the code can be read from them by
  running many codes of each kind. **The lower side is a cliff** (`tr_nscan`, 180 codes, eight
  drops): with 21 stars or fewer the first target Goomba comes 25 to 40 updates too late and no code of 79 is in
  the window; with 22 to 25, 8 of 60; with 26 or 27, half; with 28, nine of ten. **So drop 1 alone puts his code at
  about 26 to 33 stars in the pen, and drops 1 and 2 together at 30 or 31 most likely.** **Eight drops deep the drops are of two kinds** (`tr_nscan`, `tr_tier1C` four rows,
  `tr_tier1A8` tier 1's five-row codes again: 580 codes; `tier_fit.py`). Drops 1, 2, 5 and 8 are hit often by codes
  with 28 to 33 stars (about one in two, one in five, one in eight, one in six), and drop 8 counts stars too (28 or
  more: 51 of 310 codes; 27 or fewer: 9 of 261). Drops 3, 4, 6 and 7 are hit once in 35 to 60 by every kind of code
  tried (21 of 735, 15 of 580, 10 of 577, 18 of 580), which is *less* than blind chance (one in 15): there the codes
  fall into two heaps on either side of the window (drop 3: around -8 and around +25). So every kind of code tried
  so far differs from his in some coarse way that these drops show.
- **"Within 200 seconds" is the last spring pass** (*inferred* 2026-12-03, late). The last pass whose lift comes
  before the pen opens is pass 39, and in rows 17 and 15 its lifts are at updates 11,940 to 11,999: 199.0 to 200.0
  seconds (higher up, pass 39 leaves Mario no time to get down to the waiting spot). So the limit he states is the
  end of the last pass in the bottom rows: his code can run that far, and then it ends beside the waiting spot,
  which a top-down code does. **Five rows of seven with one pass let go at each change of row are 39 passes: passes
  1 to 39 exactly, ending in row 17.** Tier 1 had these codes cut at pass 37 (two places short). Run to the end, the
  stars of the last one to three passes reach the star column only after the pen has opened (travel is 290 to 870
  updates), so the number of stars on the seesaw still grows during the first drops; of the 740 codes run so far
  only 50 have such a late star, one each. *Hypothesis*: his code has late stars, and that is the coarse difference the hard drops show
  (drop 1 is best at 28 to 30 stars, drop 2 at 30 to 33, drop 3's two heaps change over at about 35).
  **Tested, and not borne out** (`tr_tier1D`, 2026-12-04: 200 top-down codes run to pass 39, first pass 1 to 5,
  blaster standing; every one has one to three late stars, arriving 12,258 to 12,874; `late_stars.py`): none passes
  more than two drops in a row, the 20 codes that fill passes 1 to 39 exactly included (best `D6L.IN2.a1g1`: +14
  kill, +15 kill, then +28). With late stars the hard drops are hit about as often as blind chance instead of half
  as often (drop 3: 14 of 200 against 15 of 402 without; drop 4: 11 of 200 against 4 of 216), and drop 2 less often
  (22 of 199 against 79 of 413). So late stars move the hard drops the right way but are not the difference by
  themselves. The same 200 codes with the blaster knocked off first (`tr_tier1D_kill_auto`, `tr_tier1D_kill_noauto`):
  none passes more than two drops in a row either (173 pass none, 24 one, 3 two).
- **With the blaster off the hard drops change sides** (2026-12-04; 220 codes with it off against 780 with it
  standing, all eight drops deep). In the window (14 to 17) / codes, and the median offset:

  | Stars in the pen | Blaster | drop 1 | drop 2 | drop 3 | drop 4 | drop 5 | drop 6 | drop 7 | drop 8 |
  |---|---|---|---|---|---|---|---|---|---|
  | 28 to 30 | standing (301 codes) | 168/296, +16 | 53/300, +25 | 16/301, -6 | 9/301, -11 | 34/301, +22 | 0/300, +3 | 6/301, -9 | 43/301, +24 |
  | 28 to 30 | off (45) | 0/45, +30 | 4/45, +28 | 11/45, +17 | 1/45, -8 | 5/45, +24 | 13/45, +14 | 1/45, -6 | 0/44, +28 |
  | 31 to 33 | standing (175) | 61/175, +23 | 34/175, +23 | 6/175, +0 | 11/175, -2 | 25/175, +21 | 5/175, +13 | 7/175, -4 | 30/174, +22 |
  | 31 to 33 | off (75) | 7/73, +41 | 9/75, +24 | 13/75, +17 | 3/75, -6 | 9/75, +22 | 10/75, +18 | 0/75, -2 | 8/73, +26 |
  | 34 to 38 | standing (29) | 1/29, +29 | 2/29, +26 | 1/29, +18 | 3/29, -1 | 3/29, +21 | 2/29, +13 | 1/29, -2 | 2/29, +24 |
  | 34 to 38 | off (97) | 20/83, +22 | 8/97, +24 | 8/97, +18 | 5/97, -5 | 21/97, +20 | 6/97, +28 | 3/97, +10 | 15/97, +24 |

  Drop 6 is the sharp one: with the blaster standing not one code of 300 with 28 to 30 stars is in its window, with
  the blaster off 13 of 45 are, the median right on it; drop 3 the same way (16 of 301 against 11 of 45). Drop 1 goes
  the other way: the codes that fit it are the blaster-standing ones with 28 to 30 stars, and with the blaster off
  only codes with 34 stars or more (0 of 60 at 28 to 31). So **neither state fits all of the first drops with the
  kinds of codes tried**, and the star count read from drop 1 ("26 to 33") holds only if his blaster stood. Drops 4
  and 7 are early by 20 to 25 updates in both.
- **What drops 3 and 6 read is where the Dry Bones is** (2026-12-04; `db_ratchet.py`; the twenty twins again, with
  its place recorded every 50 updates, `tr_snap_stand`, `tr_snap_kill`). With the blaster standing and 29 stars the
  Dry Bones stays near the pivot through all eight drops (r 3.0 to 3.8 in nine codes of ten, 4.1 in one: "The output
  machine"). With the blaster off the two early Goombas swing the arm to 39 degrees at 12,572, the wall moves the
  Dry Bones to r 4.2, and in six codes of ten the lift then takes it to the far end of the arm by 12,900 (in two more
  by drop 6). The target's offset by where the Dry Bones is when the icicle leaves, all twenty codes:

  | | Dry Bones at the far end (r 5.8 or more) | elsewhere |
  |---|---|---|
  | drop 3 | +13, +14, +16, +17, +17, +26 | fourteen codes from -27 to +54, none in the window |
  | drop 6 | -6, +12, +13, +14, +14, +17, +19 | thirteen codes from -23 to +49, one in the window |

  So with the Dry Bones at the far end these two drops are nearly decided, whatever the sweep, and his run very
  likely had it there by drop 3 (13,361). (**That inference is withdrawn**, the same afternoon: a Dry Bones at the
  far end by drop 3 costs drop 1, "All trials read together".) His code is then one that gets it there: with the blaster off, 28 or 29
  stars do it in most codes but lose drop 1; with the blaster standing it needs the left arm to swing up far enough
  between drops 1 and 3, which 28 or more stars do not allow in the first eight drops.
- **The same record for 580 codes: drops 3 and 6 want the Dry Bones far out, drops 1, 5 and 8 want it near, and no
  code has both** (2026-12-04; `db_ratchet.py` on `tr_snap_kill`, `tr_snapB_auto`, `tr_snapB_noauto`,
  `tr_tier1B_auto`, `tr_tier1B_noauto`: 410 codes with the blaster off, 28 to 39 stars; `tr_snap_stand` and `tr_snapA`:
  170 with it standing). Blaster off, codes in the window (14 to 17) / codes and the median offset, by the Dry Bones'
  distance from the pivot when the icicle leaves:

  | drop | r < 3.3 (where it starts) | 3.3 to 3.9 | 3.9 to 4.8 | 5.8 or more (the far end) |
  |---|---|---|---|---|
  | 1 | **28/51**, +16 | 20/282, +36 | 0/41, -24 | |
  | 2 | 2/48, +25 | 25/288, +25 | 0/15, +31 | 6/58, +22 |
  | 3 | 0/42, +18 | 19/276, +21 | 1/12, +2 | **29/79**, +16 |
  | 4 | 5/42, +1 | 17/276, -3 | 0/12, -11 | 3/79, -8 |
  | 5 | 5/27, +20 | **69/289**, +19 | 4/12, +22 | 4/82, +28 |
  | 6 | 1/12, +10 | 16/290, +27 | 0/24, +40 | **31/84**, +15 |
  | 7 | 0/12, +10 | 12/290, +2 | 0/25, -4 | 2/83, -3 |
  | 8 | 0/6, +28 | **46/290**, +23 | 10/29, +20 | 0/82, +30 |

  - With the Dry Bones at the far end, drops 3 and 6 are in the window in three codes of eight and the median is
    right on it; with it near, one code in 14 to 18 (two heaps either side). But the same far codes never fit drop 8
    (0 of 82, 13 to 15 updates too long) and hardly drop 5 (4 of 82), which the near codes fit one time in four and
    one in six. Drops 2, 5 and 8 are the ones whose target crosses the arm while the lift is at its right end, under
    the star column (12,819, 13,671, 14,523).
  - **Drop 1 needs the Dry Bones still where it started** (28 of 51 against 20 of 323 once it has moved): what moves
    it before drop 1 is the left arm's high swing at about 12,570, during the first target's own crossing. With the
    blaster off that swing fails to happen at 34 stars or more (far end by drop 3, by stars in the pen: 28 to 30, 14
    codes of 36; 31 to 33, 51 of 152; 34, 7 of 35; 35, 5 of 63; 36 to 39, 2 of 124), and then the Dry Bones stays near
    through all eight drops.
  - Histories seen (the place at each of the eight drops): blaster off, 295 codes under 3.9 throughout, 28 at 3.9
    to 4.8 at some drop, 78 far from drop 2 or 3 on (none of them passes drop 1), 7 far from a later drop, 2 that come
    back in from the far end; blaster standing, none of 170 beyond 4.8 before drop 8 (one at drop 8). **None has it
    at its starting place at drop 1 and at the far end by drop 3**, and none goes out and in.
  - By the rates above a history "near at 1, far at 3, near at 5, far at 6, near at 8" fits the eight drops some
    hundreds of times better than "near throughout" or "far from drop 2" (rough: the product of the rates, a rate of
    0 of 82 taken as one in a hundred), if the Dry Bones' place were all that mattered. Either his Dry Bones moved more than once in the first eight drops (the lift can bring it
    back: below), or something else that no code tried has is at work at the lift-pass drops. The full-length trials
    (`warp_codes.md`, `tr_full_*`: all 60 drops with the Dry Bones every 50 updates) are there to read his run's
    history of this variable drop by drop, the same way.
- **All 60 stored times say his Dry Bones was at the far end from about drop 3 on** (2026-12-04 morning; `lift_db.py`,
  from the existing full runs, no new run). **Withdrawn the same afternoon, the inference and not the table:** the
  caution at the end of this item was the right one. In the 133 full-length trials the "near" and "far" curves
  are the star count's and the time's as much as the Dry Bones', and the far end by drop 3 excludes drop 1
  ("All trials read together"). How a stretch time goes with the lift's phase (the README's "The lift's
  period in the stored times") differs with the Dry Bones' place. Mean stretch by the lift's phase when the Goomba
  reaches x 219 (phase 0: the lift at its right end, under the star column), all Goombas of the four 32-star runs:

  | Lift phase from | 0 | 53 | 106 | 159 | 213 | 266 | 319 | 372 |
  |---|---|---|---|---|---|---|---|---|
  | Dry Bones near (r < 4.8; 156 crossings) | 166 | 163 | 174 | 193 | 189 | 214 | 188 | 184 |
  | Dry Bones far (r 4.8 or more; 328) | 172 | 171 | 177 | 175 | 180 | 196 | 200 | 185 |
  | **required (60 targets)** | 176 | 169 | 183 | 178 | 184 | 199 | 206 | 191 |

  With each curve's own spread, the stored times have log-likelihood -202.7 under "near all along" and -180.4 under
  "far all along"; the best single change is "near for the first 3 drops, then far" (-178.9). The same test on the
  four runs themselves finds their own change (targets 13, 21, 21, 22) at 15, 18, 15 and 31. In those runs, and in
  every code with the blaster standing and 29 to 33 stars (`tr_snapA`, 156 codes: none at the far end by drop 6, one
  by drop 8), the Dry Bones stays near the pivot for thousands of updates. **So his run was not of that kind**, which
  is also why those codes never fit drops 3 and 6. (How sure: against the best change point, a change after drop 6
  is 1.5 log-units worse, after drop 10 3.6, after drop 15 6.5. A caution: in the reference runs "near" is also
  "early in the run", so part of the difference between the two curves may be the time since the release rather
  than the Dry Bones; the full-length trials of `warp_codes.md` are there to separate the two.) What takes the Dry Bones out early is a high swing of the left
  arm at about 12,570 to 12,650 (the wall, r to 4.2 or 4.6) and then the lift at its right end (lift phase 0:
  12,819, 13,245, 13,671, ...). *Seen* so far with 0 to 16 stars (blaster standing: the wall at 12,573 to 12,646,
  the lift between 12,842 and 15,800) and with the blaster off at 28 or 29 stars (above). The stored times also
  need many stars (the lift's pattern is absent at 16), so the candidates are: blaster off and about 28 to 33
  stars, or something else that lightens the left arm at 12,570.
- **Once at the far end the Dry Bones is not parked there** (2026-12-04; the live logs of the full runs,
  `wp_full_N23` with 23 stars from a code among them). At most lift passes it stands on the lift again for 17 to 139
  updates (y 4.997; 27 such rides in `wp_full_N23` after 15,356), its weight off the seesaw meanwhile; and a ride
  begun before the pass carries it right and sets it down at x 215.07, back at the near end (`wp_full_N23` at
  20,487; `ms16` at 14,949 and 20,913). So "far" is a mode with its own events at every pass, and the way back in
  exists.
- **What a long stretch is** (the same log). In `wp_full_N23` target 4 takes 240: the left arm swings up to +42
  degrees at 13,520 to 13,530, the right arm dips below the ground, and from 13,510 the Goomba walks up the fixed
  45-degree slope of the ground under the arm (y = x - 221.0) at 0.022 tile an update instead of along the arm. So
  the stretch has a short mode (about 175) and a long one (230 to 240), and stored times of 193 to 199 lie between
  them. Such a swing is also what pushes the Dry Bones outward.
- **Every kind of code tried is wrong the same way at the same drops** (966 codes eight drops deep, all tiers;
  `tier_fit.py`). Median offset by drop: +23, +24, -3, -6, +21, +5, -4, +25 (wanted: 15), with spreads of 21, 9, 21,
  19, 9, 20, 15 and 8 updates; the offsets of different drops are nearly uncorrelated (|r| at most 0.23). Three
  targets are almost exactly two periods of the lift, so the stored times repeat in threes: short at the lift-pass
  drops (drops 2, 5, 8: 161, 162, 155) and long at the two after (198 and 199, 199 and 193). The codes have the same
  rhythm at a third of the depth (about 12 updates between short and long, against 38). The full runs show the two
  halves apart: the 32-star runs have the deep shorts (155 to 176 at drops 2, 5, 8) with the first long too long
  (201 to 223) and the second too short (162 to 178); the 50-star run has both longs (204 and 197, 194 and 197) with
  shorts of 177 to 181. Not every part of this is evidence: over all 60 drops the stored times at the second long's
  lift phase average 180, so 199 and 193 at drops 4 and 7 are partly his run's own chaos.
- **The nearest codes so far** (sum over eight drops of the distance from +15, capped at 40): `D6L.IN.n1g1` (29
  stars, blaster standing) +18, +24, +16, +17, +21, +11, +11, +20, all eight within 9 of the window; `U5.IN.n1g1` (32
  stars) +14, +20, +17, -18, +15, +21, +12, +17, four in the window. That the nearest of 966 unrelated codes is as
  near as the first was put at about 6% (from the spreads above), and that code's first place (row 25 at pass 1)
  cannot be reached from the entry in time; neither passes more than two drops in a row. Taken as chance.
- **The room says which way he went round: bottom row left to right, then the top row from the right**
  (2026-12-04; "The input: the star room", "Routes"). The shaft on the right serves nothing but a move from row
  15's right end to the top row's right end, and he built it twice. It is the one way to the top row that crosses
  no star's path: stars from the lower rows go up column 227 and leave along the left half of row 25, and he would
  come into the right half, three passes away from crossing column 227 (and under the hidden block on the way: the
  knock-off he names). After the top row the rows below it can be done top-down, where no star ever comes by. So
  the shape is: (row 17, where he lands, or not), row 15 left to right, the shaft, row 25 right to left, then rows
  23, 21, 19 downwards. Five rows of seven are 35 stars, 32 in the pen with the blaster standing: the count drop 1
  asks for. From (233, 16) in row 15 the next pass reaches (233, 26) 363 updates later and the trip takes about 300
  to 330 (measured in pieces), so it can be the very next pass, or one is let go. No tier had row 15 before row 25.
  **Run: the 176 such codes with plain left-to-right and right-to-left sweeps** (`tierSH` in `warp_code.py`,
  `tr_sha`; row 17 not at all, last or first; with and without the entry's star; no pass let go, one at the shaft,
  or one at every change of row; the blaster left or knocked off as he passes under it; cut at pass 37): **none
  passes more than two drops in a row** (141 none, 32 one, 3 two), and by drop they look like every other family
  (in the window 35, 18, 19, 18, 34, 6, 6, 33 of 176). The other 264 (`tr_shb`: the sweeps from or to the middle
  ladder) are queued. **Queued ahead of them: the same routes run to pass 38 and 39** (`tr_sh39a`, 280 codes;
  `warp_codes.md`): he added five passes of entry time between his uploads, so his code very likely uses passes 36
  to 39, and a route that ends in row 17 can take pass 39 and still reach the waiting spot through the donut at
  (227, 16). The full serpentine is then exactly passes 1 to 39: row 15 left to right, the shaft, 25 right to left,
  23, 21, 19 alternating, and four blocks of row 17. The same 280 codes with the eighth spring's blocks added
  where they fit are `tr_sh39aE` ("All trials read together", "Counts"). (Other moments for the knock-off give the
  same stars, `tr_killscan`.)
- **The order that needs no trip first, with the knock-off where he passes it** (2026-12-04; `warp_codes.md`,
  "Bottom-up from where he lands"). The pad of every run so far lets go of RIGHT so that Mario stops at x 218.80 and
  is bonked into (218, 18): that is our choice, not the entry's. A player who keeps walking is under (219..225, 18)
  for the entry's own pass, a start no tier had. From there the rows go 17, 19, ..., 25, and in the top row he is one
  step from the hidden block. **Run** (`tr_u5k`, 160 codes, now that a trial can make him jump): none passes more
  than two drops in a row (153 none, 6 one, 1 two).
- **Where he waits between hits does not matter** (`tr_cam`, 2026-12-04). Every trial parks Mario on the waiting
  spot between hits, low in the room, where a player would stay up in the row he is working, with the camera up
  there too. Two top-down codes run both ways (parked, and standing against the right wall of the row in hand)
  give the same stars and the same eight offsets. So the camera's height during the input phase is not a hidden
  input, and the trials stand for codes in the upper rows as well (until now this was checked for rows 15 and 17
  only, `wp_S2b`).
- **A top-down order is the one a person can enter without meeting a star** (`warp_codes.md`): every star crosses
  the rows above its block, column 227 and row 25 on its way to the pen. Bottom-up needs waits. The donuts of
  column 227 (the way down) and the ladder are both new in the live version.
- **A second target for the same guess.** His deleted first upload is a second lock by the same hand. One run of
  it gives its 60 stored times; a family of codes can then be tried against both, and a hit on either shows how he
  chooses codes. (**Tried and dropped, 2026-12-04**: "The deleted first upload", "Run in the game, and dropped".)

**All trials read together** (2026-12-04, afternoon; `pool_fit.py` on every batch up to `tr_killscan`: 2,386 codes
eight drops deep, 1,447 with the blaster standing and 939 with it off; `full_fit.py` on the 133 codes run through
all 60 drops, `tr_full_stand`, `tr_full_kill_auto`, `tr_full_kill_noauto`). The blaster is "off" for a code run by
`trialsB.sh` (names `K.` and `B.`) or with a `kill@` in it; a batch of the shaft routes is half and half.

- **Counts.** In a row from the first drop: none 1,808, one 489, two 88, three 1. Of the first eight in the window:
  none 969, one 950, two 390, three 69, four 8. If the drops were independent within a class, five or six codes would
  pass the first three; they are not (below). The codes that pass three: `D4l.IN2.a1` (`tr_tier1C`: four rows
  top-down, 29 stars, blaster standing): +15 kill, +16 kill, +15 kill, then +22, +21, -3, -13, +24; and
  `T6.LR.a1gs.m.L38` (`tr_sh39a`: the shaft route, 38 stars, blaster off): +15 kill, +14 kill, +16,
  +12, +15 kill, +36, -4, +18 (drop 3 needs LEFT; drop 4 is two updates short). `tr_sh39a` ended with nothing
  more (280 codes: 231 pass no drop, 41 one, 7 two, that one three; its twin run to pass 39, one more star and that
  one late, has +44, +15, -6: a code's neighbours are no nearer than strangers). **With the eighth spring's
  blocks** (`tr_sh39aE`, the same 280 codes with one to four blocks of column 235 added, 30 to 42 stars in the pen):
  242 pass no drop, 31 one, 6 two, one three (`T6.RL.n1g0.m.L38.E4`, 39 stars: +17, +15 kill, +17, then -6; two
  of the three need LEFT); of the first eight in the window 83 none, 113 one, 65 two, 14 three, 5 four; per drop 38,
  38, 24, 35, 83, 19, 20, 48 of 280. So 41 and 42 stars are no better at the first eight drops than 37 to 40, and
  no worse. Others with four of eight in the
  window: `D5.IN.n2g1`, `U5.IN.n1g1`, `B.D5.IN.a1g1` (+19, +15, +15, +17, +14, +19, +26 after a miss at drop 1),
  `D4h.RL.a1`, `D6L.OUT2-OUT.a4g0`, `U5.OUT-OUT2.n1g0.b`.
- **By star count and blaster** (`pool_fit.py counts`). Codes in the window (offset 14 to 17) at each of the first
  eight drops, and the median offsets (wanted: +15):

  | Blaster | Stars in the pen | Codes | d1 | d2 | d3 | d4 | d5 | d6 | d7 | d8 | Median offsets, drops 1 to 8 |
  |---|---|---|---|---|---|---|---|---|---|---|---|
  | standing | 26 | 50 | 21 | 8 | 3 | 1 | 4 | 2 | 1 | 3 | +18 +26 -6 -7 +19 -2 -6 +26 |
  | standing | 28 | 109 | 58 | 21 | 4 | 1 | 11 | 0 | 2 | 13 | +16 +23 -5 -10 +24 +2 -8 +25 |
  | standing | 29 | 198 | 114 | 25 | 14 | 9 | 23 | 0 | 4 | 21 | +16 +26 -5 -12 +22 +3 -9 +24 |
  | standing | 30 | 148 | 85 | 38 | 6 | 3 | 15 | 0 | 3 | 22 | +17 +26 -10 +4 +21 +1 -11 +23 |
  | standing | 31 | 120 | 54 | 29 | 4 | 3 | 12 | 4 | 3 | 13 | +18 +23 -6 -9 +21 +13 -8 +24 |
  | standing | 32 | 215 | 56 | 43 | 10 | 19 | 23 | 3 | 6 | 32 | +26 +24 -8 -2 +21 +4 -7 +22 |
  | standing | 33 | 190 | 50 | 41 | 3 | 8 | 17 | 1 | 5 | 15 | +26 +23 -8 -1 +21 +20 -3 +23 |
  | standing | 34 | 59 | 7 | 5 | 1 | 0 | 4 | 3 | 1 | 3 | +29 +25 +12 -5 +21 +8 -4 +24 |
  | standing | 35 | 49 | 0 | 3 | 2 | 5 | 1 | 1 | 0 | 2 | +29 +25 +0 -1 +18 +28 +2 +20 |
  | standing | 36 | 37 | 1 | 0 | 1 | 0 | 2 | 0 | 0 | 0 | +29 +26 +20 +2 +22 -3 -12 +29 |
  | off | 29 | 46 | 0 | 5 | 13 | 0 | 8 | 16 | 0 | 0 | +32 +26 +17 -12 +21 +14 -7 +28 |
  | off | 32 | 124 | 10 | 11 | 33 | 6 | 16 | 21 | 3 | 14 | +36 +24 +15 -8 +22 +18 -1 +23 |
  | off | 33 | 157 | 9 | 17 | 22 | 6 | 31 | 26 | 6 | 22 | +53 +24 +21 -9 +21 +17 -2 +25 |
  | off | 34 | 122 | 13 | 9 | 6 | 6 | 23 | 7 | 8 | 21 | +34 +24 +22 -8 +19 +28 +4 +21 |
  | off | 35 | 145 | 27 | 5 | 14 | 13 | 27 | 6 | 9 | 35 | +24 +26 +20 -2 +20 +18 +11 +22 |
  | off | 36 | 143 | 21 | 6 | 8 | 15 | 32 | 6 | 5 | 28 | +23 +24 +18 +0 +18 +28 +2 +24 |
  | off | 37 | 71 | 20 | 6 | 6 | 6 | 27 | 5 | 4 | 9 | +18 +24 +18 -5 +17 +27 +4 +25 |
  | off | 38 | 27 | 4 | 2 | 3 | 3 | 7 | 6 | 0 | 6 | +23 +21 +16 +5 +16 +29 +12 +24 |
  | off | 39 | 9 | 0 | 3 | 0 | 0 | 9 | 0 | 0 | 0 | +21 +19 +13 +10 +16 +33 +4 +23 |

  (Drops 4 to 8 are on fewer codes where a batch stopped after drop 3.) With the blaster standing drop 1 is passed
  by more than half of the codes at 28 to 30 stars and by one of 86 at 35 and 36; with it off by none of 118 at 29 to
  31 and by a fifth to a quarter at 35 to 37. As the product of a class's eight rates (the chance that one of its
  codes has all eight in the window, were the drops independent; with `tr_sh39a` as far as it had run), natural
  logarithms: off 37 or more -16.5, off 32 or 33 -18.5, off 34 to 36 -19.1, standing 32 or 33 -19.6, standing 29 to
  31 -20.3, standing 26 to 28 -22.6, standing 34 to 36 -23.0, off 29 to 31 -25.3 (one in twelve a drop is -19.9).
  So the first eight drops do not pick a star count within 29 to 40, and they put the top class with the blaster off
  about 20 times ahead of the best with it standing.
- **Sharp branches with a hard fast edge** (`pool_fit.py exact`, `hist`). The offsets at an early drop are not a
  bell: they fall in a few narrow heaps, and below the lowest there is nothing.
  - Drop 1, blaster standing: no code of 1,400 below offset 13, and the heap is right at the edge (29 stars: 34 codes
    at 14, 39 at 15, 27 at 16, then a tail; 30 stars: 36, 29, 7). With the blaster off the edge is one update later
    (35 stars: 3 at 14, 20 at 15; 36: 16 at 15; 37: 14 at 15). So **his first target made the fastest crossing there
    is**, as do half of the codes of the right star count.
  - Drop 2: the same edge at 14 and 15 (blaster standing, 33 stars: 29 of 190 codes at exactly 15), with the bulk of
    the codes at +21 to +30.
  - Drop 3: two heaps, one before the window (-28 to -1, about six codes in ten with the blaster standing) and one
    from +14 up (most codes with it off). Drops 5 and 8: one heap whose lower edge is at +11 to +14. Drop 7: heaps
    at -13 (139 of 399 codes with the blaster standing and 28 to 30 stars) and at +11 to +13 (67), with the window
    just above the second (8). Drop 4: heaps at -19 (99 of 399) and +5. Drop 6, blaster standing: a hole where the
    window is (none of 397 at 28 to 30 stars, 4 of 290 at 32 and 33).
  - As stretch times the heaps of drops 4 and 7 are at about 165 and 189 (he needs 199 and 193), and the fast edge
    is at 177 for drop 1 and at 154 to 160 for the lift-pass drops 2, 5 and 8 (he needs 178, 161, 162, 155). So
    where he is on an edge the codes are too (drops 1, 2, 5, 8: the common ones), and at drops 3, 4, 6 and 7 he is in
    a thin place between or above their heaps. In every family the lift-pass drops come out about 8 late and drops
    4 and 7 about 20 early.
- **Through all 60 drops** (`full_fit.py classes`, `like`, `curve`). 133 codes, by blaster and stars in the pen: how
  many of the 60 drops a code has in the window (mean and the most), its stretch times against the required ones
  (mean; spread of the difference; correlation), and the stored times' log-likelihood under the class (a drop's
  chance is the class's own share of stretches within the window, in eight bins of the lift's phase) beside what the
  class's own members score against the rest of the class (mean and spread):

  | Class | Codes | In the window, of 60 | Mean stretch | Spread | Correlation | Stored times | Its own members |
  |---|---|---|---|---|---|---|---|
  | standing, 19 to 21 | 8 | 4.0 (5) | 178.5 | 18.5 | +0.28 | -202.4 | -135.3 (16.8) |
  | standing, 22 to 24 | 12 | 5.5 (10) | 179.8 | 18.9 | +0.29 | -178.5 | -145.1 (4.2) |
  | standing, 25 to 27 | 12 | 5.2 (8) | 180.1 | 17.8 | +0.41 | -176.3 | -148.1 (11.2) |
  | standing, 28 to 30 | 12 | 7.2 (12) | 180.8 | 16.9 | +0.48 | -164.9 | -151.0 (8.7) |
  | standing, 31 to 33 | 12 | 6.4 (12) | 182.8 | 17.7 | +0.48 | -152.9 | -155.5 (7.7) |
  | standing, 34 to 36 | 11 | 6.4 (10) | 184.1 | 17.1 | +0.54 | -145.6 | -153.1 (8.0) |
  | off, 28 to 30 | 15 | 5.9 (9) | 181.5 | 16.3 | +0.49 | -160.4 | -144.1 (9.0) |
  | off, 31 to 33 | 18 | 6.5 (11) | 185.6 | 26.2 | +0.45 | -150.3 | -150.8 (9.8) |
  | off, 34 to 36 | 18 | 7.2 (12) | 184.5 | 17.4 | +0.50 | -143.6 | -154.6 (9.0) |
  | off, 37 to 39 | 15 | 9.2 (12) | 185.4 | 16.4 | +0.53 | -136.7 | -148.5 (7.5) |

  (The required mean is 186.0; blind chance scores -217.3 and one in twelve a drop -149.1; two codes of "off, 31 to
  33" have missed Goombas, hence that spread.) **The stored times are a plausible member of every class from 31
  stars up and of none below 28, and they get more likely with every step up in both blaster states**, to the top
  class there is with one block a pass. The mean stretch rises 0.4 to 0.5 an update a star and would reach 186 at
  about 39 or 40; the curve of stretch against the lift's phase comes nearer the required one the same way (rms
  difference: standing 10.6, 8.8, 6.7, 5.7, 4.1, 3.8 from the fewest stars to the most; off 5.0, 3.5, 3.0, 3.1). A
  released star a pass through passes 1 to 39 and the entry's own are 40 stars: **his code very likely used every
  pass or nearly, and lost few stars.** (The reading of drops 1 and 2 by themselves, "26 to 33, most likely 30 or
  31", holds only with the blaster standing and only for those two drops: over eight drops the star count does not
  show, and over sixty it does, the other way.) No code of the 133 passes more than two drops in a row from the
  first; the most in the window is 12 of 60.
- **His Dry Bones was not at the far end by drop 3** (`pool_fit.py far`; 1,062 codes with its place every 50
  updates). With the blaster off, 127 of 719 codes have it at the far end by drop 3 (first seen there at 12,900 or
  12,950 in 86, at 13,350 in 41) and 77 pass drop 1: **none does both** (7 were expected with the star counts kept
  apart, 14 without). The cause is in the order of things: the wall pushes the Dry Bones out (r 3.03 to 3.7 or 4.1)
  between 12,500 and 12,600, during the first target's own crossing, and the swing that does it makes that target
  late: the 86 codes that are far by 12,950 have drop 1 at a median of +54 (none in the window), drop 3 at +15 (40
  in the window), drop 6 at +15 (38), drops 5 and 8 at +28 and +29 (2 and none). With the blaster standing one code of
  343 is far by drop 3 and seven by drop 8. So "far from about drop 3 on" is out, and with it the thought that the
  Dry Bones went out and came back in between drops: the far end makes the lift-pass drops later, not earlier.
- **After drops 1 and 2, drop 3 is rarer than usual** (`pool_fit.py given`). Blaster standing, the 81 codes that pass
  drops 1 and 2: drop 3 in the window in 1 of 79, drop 4 in none of 64, drop 6 in none of 64, drop 7 in 1 of 64
  (drop 5 in 6, drop 8 in 13). Blaster off: none of 8. Of the 474 that pass drop 1 (standing): drop 2 81, drop 3 27
  of 467, drop 4 17 of 389, drop 5 49, drop 6 2 of 387, drop 7 11, drop 8 54. So the codes that are right at the two
  easy drops are, as a class, wrong at the four hard ones, and no coarse property found so far moves them (`ms50`,
  the run with 50 stars from jumps, had all four of those within a few updates and the lift-pass ones 16 to 20 long).
- **Late stars** (`pool_fit.py late`; a star still on its way when the pen opens comes down the shaft onto the left
  arm between 12,279 and 12,874). 882 codes have one to three (1,116 standing codes and 388 off codes have none;
  one: 214 and 301; two: 45 and 92; three: 72 and 158). `warp_code.py score` counts only the stars in the pen at
  12,233, so "stars" in every table here is that count. With the blaster standing and 29 to 31 on time, three late
  stars pass drop 1 in 27 codes of 33 (none late: 181 of 335) and move drop 3 into its upper heap (medians +18 to
  +26); one late star leaves drop 3 where it was.
- **Simple features of the pen phases do not predict the heaps.** A regression of each drop's offset on the count,
  the blaster, the late stars and the low harmonics of the pen phases (periods 462, 98, 66, 42, 33, 21), judged on
  codes left out (1,783 codes): R squared 0.02 to 0.06, and 0.15 at drop 6 from count and blaster alone.
- **When in a pass he knocks the blaster off is not an input** (`tr_killscan`): the knock-off at 4,678, 4,703,
  4,763, 4,793 and 4,818 gives the same 35 pen entries and the same eight offsets as `S5.LR-RL.a1g0.m` at 4,733.
- **A star's journey is a table and one rule** (`pool_fit.py travel`, `warp_codes.md` "Each block's travel time"):
  66,000 journeys of 2,004 codes matched star for star. So a code's pen can be worked out without playing its 170
  seconds, which is what a faster test needs.

**What this comes to.** The stored times have now been read for everything coarse they hold: many stars (a block at
nearly every pass), the Dry Bones near the pivot early, the blaster more likely off. Beyond that the 60 numbers
separate one code from the next only by being matched, and the trials say how rare a match is within the right
class: all of the first eight drops by one code in 10^7 to 10^8 (fewer still if the hard drops lean against the easy
ones, as drop 3 does), each further drop one in 6 to 12. So a wrong code is told from his within eight to ten
drops, and the lock falls only to a list of codes that contains his. Guessing
by hand-made families at 13,000 codes a day is the wrong scale for that; the next step is the rate
("Recommendation").

My estimate of the chance that his code is in the families we would think of and could cover: perhaps one in ten
at the game's rate, more with a faster test (below), and both numbers are guesses. What argues for a pattern: he
entered the code many times over by hand (once or more for every round of placing the 60 springs, for two uploads),
a step every four seconds for three minutes. What argues against: he knows what a keyspace is (the video counts
his), and a list on paper beside the console is as easy to follow at that pace as a pattern.

**Other lines** (none promising)

1. **The same guessing on an exact simulator** of both phases, if the game's rate turns out too low for the
   families worth trying. It needs the star room and the journeys as well as the machine ("For a simulator").
2. **An input class that is not chaotic.** Not seen at any star count tried (0 to 100), but only spread-out inputs
   were tried. Untried: many stars in one identical state (they stay identical, weigh as K stars, and at about 80
   one landing takes the seesaw to its top speed, which erases its speed). Even if such a class is tame, a tame
   machine answers with a regular pattern of passing times, and the lock stores 60 unrelated ones; it would need
   some 60 separate handles, and a star is not one (it lands every ~43 updates for the whole run).
3. **A record instead of a clear:** the most kills in one run (see "How hard is it").
4. **His other lock** ("A little hunk of chaos", 9DN-B4P-RHF; the first half of the video): by the video's own count
   its output is worth about 10^20, not 10^64, and half of its input is entered *while* its machine runs (35 timed
   steps left or right), which is exactly the handle this level lacks. Not looked at; a different level.
   **Set aside** (owner, 2026-12-03: of no interest unless solving it would help here). It would not: the two
   levels share no machine and no secret, and the only gain would be a sample of how he chooses codes, which a
   search there would not give (a lock of 10^20 with a larger input has many solutions, and a found one need not be
   his). The sample of his hand that does bear on this level is his deleted first upload of it ("A second target
   for the same guess" above).
5. **A second player.** In co-op one player could go to the cell and another stay in the star room and release
   stars during the output phase: an input that acts late, which would make the lock steerable drop by drop (try
   the options for the next drop, keep one that kills). Not a way to a clear that counts: by the game's own rules
   a clear in any multiplayer mode does not change a course's clears, and a first clear cannot be earned there
   (Super Mario Maker 2 wiki, "Multiplayer"; not checked in the game). It would also need two-player play in the
   recomp, which has title-screen play only. Not followed.

**Recommendation** (2026-12-04, afternoon). The guessing line is still the only one with odds. Today's reading says
which codes, and that the number of them is the problem.

1. **Which codes.** A block at every pass, 1 to 38 or 39, so 37 to 40 stars; the rows whole, one after the other; the
   route by the shaft with the knock-off on the way up (blaster off), or a route that leaves the blaster standing and
   keeps off the three blocks behind it. `tr_sh39a` and `tr_sh39b` are the first 700 of these (plain sweeps).
2. **How many.** Six rows, each swept in one of six plain ways, is 46,656 orders for one route; with the routes, the
   place of row 17, the entry's star and a pass let go or not, about 10^6. With any order inside a row (5,040 for
   seven spring columns) it is 10^4 for a single free row and 10^7 for two, the others plain. The game does 13,000
   codes a day on this Mac beside the other level's watcher.
3. **The rate, in three steps** (estimates, nothing built):
   - *Trials that share their beginning.* **Built and checked the same afternoon** (`LOCK_TRIAL_TREE`,
     `LOCK_TRIAL_STOP_MISS`; `warp_codes.md`, "Codes that begin the same share that part of the run"): codes with the
     same first rows run from one fork taken where they part, a tree of forks instead of one fork at 1,980, and a
     trial can end at the first drop it misses. Exact, since the game still does every update: 24 codes give the
     ordinary mode's lines event for event, and a stopped line is the full line cut short. What it saves is the
     shared part, so it depends on the family: a fifth for codes that part in the first rows (timed), and by a count
     of updates, not timed yet, about 3.5 times for every sweep of the last row (the last row, the wait for 12,233
     and the first drop are still run for every code) and about 8 times where only the last few places differ.
   - *The pen written in directly.* Fork at about 12,150 and set each star to its pen state. Needs a dump of one orbit
     of the pen and each star's journey exactly: the table and the bump rule of `warp_codes.md`, or only codes that
     the table shows free of bumps (six in ten). A code then costs the drops only, and stops at the first one
     missed: about 15 times, some 200,000 codes a day. The game still runs every update, so it stays exact.
   - *A simulator of the output phase to about drop 8* (the stars on the arm, the seesaw, whose law is known,
     Goombas, Dry Bones, lift, the blasters' timetable), fed by the journey table, with the game confirming what
     passes. 10^5 times the game's rate or more on a GPU: families of 10^10 and beyond, which is every row in any
     order with two or three rows free, or a pattern with a slip or two in it. **The owner's call** (2026-12-02:
     no simulator yet). It is the only step that reaches codes that are not plain.
4. **Cheap and still worth doing in the game:** whether codes of more than 40 stars fit better still (two blocks at
   a pass from a seam: full-length trials of 43 to 46 stars; the eighth spring's blocks are measured and give up to
   44, and `tr_sh39aE`'s 41 and 42 are neither better nor worse over eight drops); `T6.LR.a1gs.m.L38`'s neighbours.

The lock itself stays out of reach: it is much the strongest of the four here (N7Q-04Y-GSF fell to a search on a
simulator, 3V8-C74-BMF is one input in 10^9, this one is one in 10^64).

**Where it stands** (2026-12-04, evening)

- **The plain families, as far as run.** The rate step is done and measured: 0.87 s a code on three jobs, about
  99,000 codes a day (`warp_codes.md`, "The shaft routes with every sweep"; 40 codes shared with earlier batches
  come out the same, line for line). The first variant of the shaft route with every sweep, 6,656 codes: 5,281 pass
  no drop, 1,228 one, 134 two, 11 three, **2 four, none five** (both run on through all 60 drops: the fifth is
  missed). With `tr_shb` and `tr_sh39b` (684 codes, one passes three) that is about 10,000 plain codes in all. The
  rest of the plain families is 200,000 to 300,000 codes, two to three days of this Mac. **Not started.**
- **A judgement of the maker** (2026-12-04): he almost certainly drew the code of each level separately at random. That
  stopped the work on the deleted first upload ("The deleted first upload"). It takes the ground from under
  the plain families of the live level as well. They are worth their days only if his code is a pattern a person
  would choose; a drawn code of this form is one of 5,040 orders for each row of seven spring columns even with the
  rows whole and in a plain order, 10^18 for five rows and 10^22 for six, which neither the game nor any simulator
  enumerates. So by that premise the remaining queue should not run.
- **Whether anything else is left** (the record read again for a line that does not guess; nothing new
  run). What made the Magikoopa lock fall was input given *while* the machine runs: try the options for the next
  check, keep one that passes. Here that needs something of Mario's that reaches the Goombas after 12,300, and
  nothing does:
  - every input he has in the cell (LEFT, RIGHT, DOWN, the two alternating, LEFT after the hit) leaves every Goomba
    and the Dry Bones bit for bit as without it, to the end of the run (`cell_inputs.md`); the cell gives him 0.012
    tile, and a jump is deadly from 12,895 on;
  - what he shares with the machine besides (the camera, the blasters' record of live shots, the gameplay random
    generator) therefore carries nothing from him either, whatever it does inside: those same runs would show it;
  - a star cannot be held back: the longest journey seen is 860 updates, so the last one is on the arm by about
    13,100 (drop 2), and the roof's right half, the one place a star stays, opens only to Mario;
  - his fall is no handle: *inferred*, the stored first time sits on the fast edge of the trials' standing fall to
    the update (drops 1 and 2), and a landing 23 updates late fires the first target at 12,534, which would then
    have to cross in 158 or 159 where the fastest crossing seen at that drop is 177. So his own fall was the plain
    one, and another fall only gives another wrong machine.
  With no late input the 60 drops are one test of the whole input. A change of one star by one update is at full
  size within three drops, so a code that passes k drops has no neighbours that pass k + 1 (seen: `T6.LR.a1gs.m.L38`
  and its twin), and there is nothing to climb. An input that is not his clears once in 10^57 to 10^64.
- **So: with a drawn code, no line with real odds is left.** What would change that is from outside the level: how
  he drew the code (a generator with a small seed space, or a draw over a small family, would make it countable),
  or his code itself.
- **The search for structure** (2026-12-04: is there a structural attack or a symmetry that reverses the
  combination or greatly narrows the search? All of it in `structure.md`, 334 runs in the game with a new poke entry of the trial hook). What it
  settled:
  - **The key, exactly.** A shaft star's pen state is its entry update mod 462, and the release maps the 462 onto
    **424 ways out** under the pen (53 phases share 15 ways: stars held against the side of the dotted-line block
    lose their sideways place). States beside the shaft's family, the top row's, are funnelled at a corner of the
    pen's right wall. That is the one real symmetry found; it takes a factor 24 off 10^56.
  - **Where the chaos is.** Not in the seesaw's two numbers: a speed difference is contracted at every brake and
    vanishes exactly (12 of 24 pokes of 10^-6 either way did); an angle difference never shrinks and is erased
    only by an exact return to level (2 to 18 a run). It is in the stars' whole-number clocks: once a difference
    makes one star land an update early or late, the run is another run for good.
  - **No slow start.** Of 83 smallest changes of one star (its clock one update, or its place 1 or 6 px), every
    one alters the seesaw from that star's first landing; the first Goomba's arrival moves by a median of 3
    updates, 31% stay within one update at drop 1, 22% at drop 2, 11% at drop 3, which is chance; none keeps the
    first three. One star late and another early is no gentler. So there is nothing to climb and nothing to search
    drop by drop, with or without a simulator, by hand or frame-exact.
  - **No trace.** The one thing a star keeps for the whole run, its sideways place, explains R2 0.0000 of 7,970
    stretch times; the stored times have no period beyond the lift's.
  The 60 drops are 222 bits of output on 182 bits of key, mixed from the first drop: among keys a person can enter
  his is almost surely the only one that clears, and the stored times give it up only to a full run of each
  candidate.
- **Two more directions probed** (2026-12-04: can one compute backwards from the output that is needed to the
  states before it, and is there more hope in an input only a tool can play?
  `structure.md`, "Working backwards from the output" and "A tool-assisted key").
  - **Backwards: no.** Measured on 21,014 crossings of 201 traced runs (`back_reach.py`, nothing new run). A stretch
    time is read off the seesaw's angle while the Goomba crosses (the angle alone gives R2 0.88). The seesaw's two
    numbers at the Goomba's entry give half a bit of the 3.7 a drop asks; 80 updates earlier 0.16 of a bit, 300
    earlier 0.01. Given the time to one update, the angle at the entry has 0.60 of its full spread and the angle
    100 updates before it 0.97. So the output reaches back about 100 updates through the seesaw, less than one
    Goomba interval; before that it is carried by every star's place and clock (about 300 bits for 37 stars), of
    which a drop fixes 3.7 and names none. A backward search walks that larger set and can test "every star was
    in the pen" only at the far end; a meeting in the middle has no small middle.
  - **Tool-assisted: more keys, no way to find one.** Frame-exact jumps reach any of the 424 ways out for up to
    104 stars: about 10^112 keys, some 10^48 of which clear. After the release a tool has what a hand has: the
    drop on time or one update late (already in "once in 12"); every other input in the cell changes nothing, bit
    for bit. Stars still on their way are the one part of a key that acts late, and the last arrives by about
    13,050, which lets drops 1 to 3 be settled in turn and no more. Changes of two stars designed to cancel (two
    stars one update apart moved apart by one update each, 16 pairs with controls; `pr_A`, 102 full-length runs)
    put the seesaw 1 degree off after a median of 340 updates, as single moves do (273 to 388), and none of 37
    keeps the first three arrivals. So a search over such keys settles three drops, perhaps four or five, and
    then pays a factor 7 to 12 a drop like any other: **10^56 to 10^62 full runs**.
  - **What would open it for a tool-assisted run is the cell, not the key** (reasoning from the measured trigger):
    the icicle leaves 26 updates after Mario's x first goes below 234.5, and a target's arrival is known 95
    updates ahead. A way to cross that line at will would time every drop to its Goomba with any stars or none.
    The cell gives him 0.012 tile; nothing tried moves him, and no glitch was looked for.
- **Read once more** (2026-12-05: can a video game lock really be this strong? `structure.md`, "Where the mixing is, and what each
  usual attack would need"). Two runs with the cap hook, two with a delayed start, the old logs read again.
  - **Four more ways round the key, closed.** The refused shot at 12,325 is the area's cap of 100 loaded enemies
    and objects ("The output machine"): it binds for two updates and never again, and from the cell Mario adds
    nothing to that count. The gameplay random generator does not reach the machine, and neither does the moment
    he starts ("The random generator"). The icicle needs Mario below it, so not from the star room; and in the cell
    its line is the middle of his 0.012 tile at the top of a shift ("The icicle's trigger").
  - **Where it mixes** (measured on `ms32`): a star's flight lasts 42 + ceil((drop in height - 1.3125) / 4), and
    the sum of those roundings is all a star keeps of a run. One e-folding in 200 to 250 updates, about 1.3 a drop.
  - **The usual attacks, one by one** (the table in `structure.md`): each needs something this machine does not
    give: few keys, parts of the key that act apart, a change that stays unread, a dial finer than one update of
    one star, a small state to work back to, or an output that can be aimed.
  - **So what it is.** A one-way function is cheap to build when it may be slow: this one takes 300 seconds and
    17,700 updates of mixing for one key. The maker added what turns chaos into a lock: the whole key goes in
    before the machine starts, the player is shut out once it runs, and 60 drops ask for more bits (222) than a
    key a hand can enter holds (182). N7Q-04Y-GSF fell because it took input while its machine ran; 3V8-C74-BMF's
    key is 38 bits. Neither is so here.
  - **What it would still fall to.** His key (from him). A family of keys small enough to enumerate that holds
    his: 10^5 a day in the game, 2 * 10^8 to perhaps 10^10 on a simulator of both phases (`structure.md`, "The lock
    in bits, and what brute force would cost"), against 10^22 for six rows each in a
    drawn order and 10^51 for a drawn order of all the blocks. A flaw in the cell: every piece of it that could be
    reached has been tested and holds, and the maker is a glitch finder by trade. None of the three is in hand.

## For a simulator

Not started (owner, 2026-12-02). What it needs, from the state at 12,233:

1. The seesaw (profile 24, vtable main+0x2940888): done as a law and checked bit for bit (`seesaw.md`, `seesaw.py`);
   left to read: the "blocked" ray (main+0xe2d2e0) and how the arm carries its riders (collision shape at +0x3f0).
2. The star (244, main+0x292d6a8) bouncing on the moving arm, the ground and the lift (course object 11 at (210, 4),
   3 wide, top y 5.0, moving x 207.5..213.5 on a fixed path: 14 to 16% of landings with many stars).
3. The Dry Bones (162, main+0x28df8a0); the Goomba (95, main+0x28eb420) from the blaster (62, main+0x28e1940; on a
   track), on the note block (36), the seesaw and the diagonal conveyor.
4. The icicle (47, main+0x293bbf0) and the cloud: the kill's exact box (fitted so far: dx <= 0.732, dy <= 0.836, a
   Goomba of one update against the icicle of the next; `star_effects.md`). The corridor needs no model: the hit
   times are a table, and Mario's cell is the period-6 rule above.
5. For the input phase: the star's journey from each block, including the bumps from later jumps and the extra 9
   updates on the right half (`many_stars.md`), and the springs' timetable.

## Open questions

- The maker's number of stars (32 to 40 by all 60 drops, most likely 37 or more; whether more than 40, which one
  block a pass cannot give, fits better still), whether his blaster stood, whether his code is spring-timed, and how
  he entered the room (walking or running).
- Why every family is off the same way at drops 3, 4, 6 and 7 (the heaps at stretch 165 and 189 where he has 199 and
  193), and what in a code decides which heap a drop falls in: no coarse feature found does. (2026-12-05, from
  `pool_fit.py counts`: it need not be a feature at all. In the best class, 171 codes with the blaster off and 37
  stars, the share in the window at drops 3, 4, 6 and 7 is 8, 7, 8 and 5%, which is the plain chance of one in 12 to
  15; what stands out is drops 1 and 5 at about 30%, where the slow load decides.)
- The star's journey as a model instead of a table: the nine updates are the eighth spring and the large jumps are
  bumps from later hits (`warp_codes.md`), both seen, neither read in the code.
- The exact reach and head rules in
  the code (13 px and 2 px are fitted to probes 0.1 to 0.2 px apart); the way from the top rows to the waiting spot
  (the vines at x 236 and 238). (Answered 2026-12-05: a spike trap is under the donut (233, 14); under the donut
  (227, 14) is a mushroom platform's cap, so that one is no hole. "The input: the star room".)
- (Answered 2026-12-05: blaster 98's shot at 12,325 is refused by the area's cap of 100 loaded enemies and objects,
  "The output machine".) Scripts that number Goombas by firing order must still drop that Goomba (`more_stars.md`).
  Not read: why the tall blaster makes nothing when the cap would let it (its muzzle is shut in by bricks).
- The Dry Bones: how it comes back in from the far end, whether the lift can take it at any r, and its place in
  his run after the first drops (near the pivot through drop 3 at least).
- Whether an input class exists in which the machine is not chaotic ("Attack strategy", item 2).
- (Answered 2026-12-05: the gameplay random generator's values do not reach the machine, and a delayed start is the
  same run shifted; "The random generator".)
- A star released late (still on its way at 12,233): what it does to drops 3 and later, one star at a time.
- (Done 2026-12-04: the first upload's 60 stored times, `warp_codes.md`.) Why the LEFT jitter has period 5 while
  invincible and 6 otherwise.
- The kill's exact box from the icicle's code; the seesaw's blocked test and how it carries riders.
- Why 122 Goombas for 60 drops: the even ones are never targets (drop 1 could also take Goomba 0).
- The five actors of profile 2 at (0, 0), and what the corridor's P-switch rider and the last spring do in detail.
- Course World play against title-screen play for this level (it has matched for the other two levels).

## Files

| File | What |
|---|---|
| `course/` | the served `course_data.bcd`, its decryption, `level_info.json` |
| `course_TG3-PP3-W3G/` | the maker's deleted first upload of the level (2026-09-12), from the Wizulus mirror: `.bcd`, decryption, `level_info.json` |
| `versions.py` | the first upload against the live one: header fields, objects in only one of them, the two machines side by side, the corridor's text |
| `machine_map.py` | the map above (solids only; `tools/course_map.py` hides ground under semisolid backdrops); also reads the icicle list (4 bytes each at area + 0x2CC74, count at header + 0x44). Since 2026-12-03 conveyors and steep slopes are drawn from their left tile and icicles two tiles high (before, the cell's conveyor, the exit conveyor and the diagonal one were drawn a tile or more to the left) |
| `timeline.py` | a run's stars, hits, Goombas, deaths and drops from its `live.bin` and `die.txt` |
| `stages.py` | a Goomba's trip by stage, the 60 required stretch times, the seesaw's angle from the Dry Bones |
| `seesaw.md` | the seesaw: its state (angle and speed), the law from loads to angle, weights, what a star landing does (2026-12-02) |
| `seesaw.py` | replays the seesaw's update from a run's memory dump (`LOCK_MEM_OUT`) and checks it bit for bit |
| `star_effects.md` | measured: whether star effects add, how fast one-star differences grow, the kills and the kill offset (2026-12-02) |
| `star_effects.py` | the tables of `star_effects.md`: stars' pen phases, additivity, pairs, kills (from the live log), near misses |
| `star218.pad`, `star219.pad`, `stars218_219.pad`, `stars230_231.pad`, `stars219_230_231.pad` | the inputs of `star_effects.md` (stars from blocks (218,18), (219,18) at 2,034 and (230,18), (231,18) at 2,258), then the waiting spot; full length |
| `wait.pad` | no stars; Mario at the waiting spot by ~2,400, then idle to the end |
| `three_stars.pad` | three stars, then the waiting spot |
| `many_stars.md` | measured: the output machine with 16 and 32 stars (jumps release blocks; the seesaw near level, not held; one-star differences separate as fast as with few stars; Goomba statistics close to the lock's) (2026-12-02) |
| `many_stars.py` | builds the many-star pads (`pads`) and the tables of `many_stars.md`: input map, seesaw, Goombas, pairs |
| `more_stars.md` | measured: inputs of 50, 67 and 100 stars (all six rows, by the vine at x 217), the seesaw's regime with them (left arm down, never held), a clean one-star twin at 100 stars (as chaotic as ever), the Goomba statistics against the lock's (they move away beyond 50 stars), the extra Goomba at 100 stars (2026-12-03) |
| `more_stars.py` | builds those pads (`pads`) and the tables of `more_stars.md`: route, twin, regime, goombas (regular Goombas only) |
| `stars50.pad`, `stars67.pad`, `stars100.pad`, `stars100_twin.pad` | the inputs of `more_stars.md`: rows 18, 20, 16; also row 22; all six rows; the last with the jump under (234, 16) 256 updates later; full length |
| `spring_codes.md` | measured: the bonk map (where Mario must stand for a spring's pass to release which block, and when), the compiler for spring-timed codes, the first natural codes run to the third drop (2026-12-03) |
| `spring_code.py` | `build`/`plan`: a list of standing places (rows 15 and 17), one per spring cycle, to a pad; `check`: a run's stars, lifts and pen phases against its code; `natural`: the named codes |
| `code_S1.pad`, `code_S2.pad`, `code_S2b.pad` | natural codes (to 13,400): S1 all of row 18 then all of row 16, a block a pass; S2 the spring columns only, same rows, from the compiler before its donut fix (Mario dies); S2b the same code from the fixed compiler |
| `warp_codes.md` | measured: any spring-timed code tested exactly by placing Mario (`LOCK_WARPS`) and in a trial loop (15 to 25 s a code); release times of all six rows; standing position; the roof and the coin blaster; the order a person can enter; tier 1 and its result; the first drops as a star counter; each block's travel time; the state of the batches (2026-12-03, 2026-12-04) |
| `warp_code.py` | `plan`, `run`, `check` (one code by warps in a plain run), `trials` (codes or `tier1` to trial lines; `NAME/n` cuts a tier-1 code after n places), `score` (a batch's results per code), `family` |
| `trials.sh`, `trialsB.sh` | a batch of codes from one fork of the game (at 1,980; `trialsB.sh` knocks the roof's coin blaster off in the base run and forks at 2,262); since 2026-12-04 each result also has the Dry Bones' place every 50 updates (`LOCK_TRIAL_SNAP`, "snap") |
| `lift_db.py` | the stored times against the Dry Bones' place: the required stretch times by lift phase (`phase`), each full run's curve split by the Dry Bones' place (`curves`), and the likelihood of "near", "far" and a change between them (`fit`) |
| `db_ratchet.py` | the Dry Bones' distance from the seesaw's pivot from those snapshots: each drop's hits and median offset by it, per blaster state; when it reaches the arm's far end, by star count; `--list` per code; `--live` through a plain run's live log |
| `late_stars.py` | per code, the stars that reach the star column after the pen has opened, and each drop's hits by the number of stars on the seesaw when its Goomba is fired |
| `full_fit.py` | the codes run through all 60 drops (`tr_full_*`): per code and per class (blaster, stars) the drops in the window, stretch against required, the Dry Bones' place; each drop by that place (`state`); the stored times' likelihood under a class against the class's own members (`like`, `LIKE_LOO=1`); the lift-phase curve (`curve`) |
| `pool_fit.py` | every trial batch as one sample: the first eight drops by blaster and star count (`counts`), the offsets' heaps (`hist`, `exact`), the later drops given the first (`given`), the Dry Bones against drop 1 (`far`), late stars (`late`), the nearest codes (`best`), each block's travel time and how far a plain table goes (`travel`) |
| `mx_queue.sh` | runs a list of variants of the shaft route with every sweep (`warp_code.py tier_mx`, `gen_codes`) in the shared-prefix mode with the early stop, detached; resumes from its own output; summaries in `scratch_spring/mx_summary.txt` |
| `v1_code.py`, `v1_queue.sh` | the deleted first upload in the trial loop (2026-12-04): its room's tables, codes, probe and families, a scorer for its machine; the queue of its families. **Stopped and not to be taken up again** (owner, the same day): a record of that machine only |
| `structure.md` | **the search for structure** (2026-12-04): the star's law, the key exactly (the pen, its corner, the release map: 424 ways out), what the seesaw keeps and forgets, the same code with the seesaw disturbed, the smallest changes of a key, whether the key shows in the output, and what follows; working backwards and a tool-assisted key (the same night); **where the mixing is, what each usual attack would need, and four more ways round the key closed** (2026-12-05: the spawn cap, the random generator, the icicle from the star room, a delayed start) |
| `poke_trials.py`, `poke_read.py`, `move_read.py`, `release_read.py`, `pair_read.py` | trial files with poke entries (`build/smm2_rrb6`): the seesaw's speed or angle changed once (`seesaw`), one star set to a neighbouring pen phase (`moves`), every shaft star set to other phases to see all 462 at the release (`release`), two stars one update apart moved apart, with controls (`pairs`); and their readers |
| `back_reach.py` | how far back a stretch time reaches: the stretch against the seesaw's angle over windows of the crossing and against its angle and speed at one update before the entry, from the traced batches (`pk_A`, `mv_A`); no run needed |
| `star_pen.py`, `star_law.py`, `struct_cache.py`, `struct_seesaw.py`, `key_imprint.py` | the pen's plain model (a star's state at 12,233 from its entry); the star's flight law and landings against a logged run; a plain run's live log as arrays; the seesaw's angle and speed per update from a dump or a `.fld` file; does the key show in the stretch times (the stars' sideways places, the same code disturbed) |
| `star_rule.py` | a star as a function (`structure.md`): the one-line landing rule with the arm's angle given, counted on a logged run and its misses listed; how far a clock of fixed period is off n bounces on |
| `tier_stats.py`, `tier_fit.py` | a batch's results by family and sweep; by stars in the pen (in the window and median offset per drop), and a straight-line fit on the pen-phase histogram |
| `cell_inputs.md` | measured: what LEFT, RIGHT, DOWN and jumps in the cell do to each drop (on time or one late, chosen per drop by a mod-6 jitter phase; drop 1 also +2), the random seed (no effect, but `SMM2_SEED` does not reach the gameplay generator), staying up over the opening and reaching the pen (both fail), the y 5.0 surface (the lift) (2026-12-03) |
| `reverse_tree.py` | what a required stretch time tells about the seesaw (the fourth level of a reverse tree), from the twelve full runs with a dump |
| `cell_inputs.py` | the tables of `cell_inputs.md`: drops against a reference run, jitter phases and the rule, run comparison, pad writer |
| `lift_pattern.py` | the lift's period (426) in the required times and in the many-star runs: correlations, best periods, the fitted sine (2026-12-03) |
| `fall_left.pad` | `wait.pad` with LEFT and Y held from 12,232: the chute has no ledge where the Goombas cross it (run `p_fall_left`) |
| `star_power.md` | measured: Mario invincible in the cell (659 updates from a star he touches; the route to one; the blasters are not hurt; the bumper in the chute's right opening; a late landing changes the first Goombas) (2026-12-03) |
| `starpower_early.pad`, `starpower_late.pad` | hit (218, 16) from row 15, meet its star on the vine at x 227, then the waiting spot; `late` is the same 9,728 updates later (touch 11,966), full run to 13,559 |
| `starpower_left.pad`, `starpower_right12232.pad`, `starpower_right12251.pad` | `starpower_late.pad` with LEFT in the cell, RIGHT + Y from the opening (the 23-update-late landing), RIGHT from 12,251 |
| `left_hold.pad`, `left_select.pad`, `stay_up.pad` | `cell_inputs.md`'s inputs: LEFT held from 12,320 (full length); LEFT around drops 2, 4, 5 (to 14,300); a jump over the 12,233 opening (to 13,400) |
| `stars16.pad`, `stars16_late234.pad`, `stars16_late234b.pad`, `stars32.pad`, `stars32_no222.pad`, `stars32c.pad`, `stars32c_late234.pad` | the inputs of `many_stars.md` (all of row 18 by jumps from gap row 17; with `stars32*` also row 16 from gap row 15), full length |

Runs of the search for structure (trial batches with `build/smm2_rrb6`; `structure.md`, `warp_codes.md`): `pk_test`,
`pk_A`, `mv_test`, `mv_dbg`, `mv_A`, `rl_A`, `pr_A`. Plain runs of 2026-12-05 with `build/smm2_rrb7` (the hooks
`LOCK_CAP_OUT` and `LOCK_RNG_KICK`): `cap32` (`stars32.pad`, full length; `cap.txt` is the area's counts by category
and every call of the spawn check; every actor from 12,200), `kick32` (the same pad to 15,000 with
`LOCK_RNG_KICK=1900:1`), `dly60` and `dly61` (`three_stars.pad` to 14,000 with 60 and 61 more idle updates at the
start, every actor from 1,900; pads in `extracted/levels/RRB-LMG-Q4G/pads/`).

Runs (in `extracted/levels/RRB-LMG-Q4G/runs/`, made with `LOCK_LIVE_OUT`, `LOCK_LIVE_FROM=1900`, `LOCK_DIE_OUT`,
`TRACE_LEN=0x240`): `wait1` (Mario stays in row 17), `cell1` (`wait.pad`), `stars3` (`three_stars.pad`); `holdL`,
`holdR` and `jump` (`wait.pad` to 12,700, then the input, to 13,150; live log from 12,700); `right1`, `donutA`..`D`,
`starsA_short` are short route probes. `f218`, `f219`, `f218_219`, `f230_231`, `f219_230_231` (full length, with a
seesaw dump; `star_effects.md`), and the probes `p_*` for them. `ms16`, `ms16_late`, `ms16_late234b`, `ms32`, `ms32_no222`, `ms32c`,
`ms32c_late` (full length, with a seesaw dump; `many_stars.md`), and the probes `ms_*` for them. `ms50`, `ms67`, `ms100`,
`ms100_twin` (full length, with a seesaw dump; `more_stars.md`), and the probes `mp_A`, `mp_B`, `mp_100a`, `mp_100b` for them. `d_left12320`, `d_left12321` (full length), `d_sel1`, `d_sel2`, `d_j1_*`, `d_seed5`, `d_seed99`, `d_up12228`,
`d_pen_probe`, `d_donut227`, `d_donut227b`, `d_donut233` (`cell_inputs.md`), `d_donut227c` (2026-12-05: `pads/donut227_centre.pad` with `LOCK_WARPS=2300:3640:240`, to 3,000, every actor from 2,250). `p_fall_left` (`fall_left.pad`, to 12,832, every actor from 12,200).
`sp_route1`..`sp_route6`, `sp_late1`, `sp_right1`, `sp_right2`, `sp_left1`, `sp_fast1`, `sp_fast2` (`star_power.md`; `TRACE_LEN` 0x3000 or 0x27e0).
`sc_pA`..`sc_pE`, `sc_p15A`, `sc_p15C`, `sc_p15E`, `sc_p19`, `sc_pDon`, `sc_pSpot` (bonk-map probes, every actor from 1,900), `sc_S1` (S1 as written), `sc_S1_donut`, `sc_S1_hole`, `sc_S2` (Mario died in the donut's hole), `sc_S2b`
(to 13,400, with a seesaw dump; `spring_codes.md`; scripts and probe pads in `extracted/levels/RRB-LMG-Q4G/scratch_spring/`). `sc_corr_run`, `sc_corr_idle` (to 2,300, trace only: RIGHT + Y held through the corridor; no input
at all, where Mario never enters the pipe; pads in `extracted/levels/RRB-LMG-Q4G/pads/`).
`wp_S2b`, `wp_D_LR`, `wp_kill_D` (plain runs by warps, to 13,400; `warp_codes.md`), `wp_tw_stand`, `wp_tw_kill` (the
twin code `D4m.LR.a2` with the roof blaster standing and knocked off, every actor from 2,150, to 13,400), `wp_dbK`
(`D4m.IN.a2` with the kill: every actor, and the first 0x900 bytes of the seesaw and the Dry Bones each update,
from 12,200), and the trial batches `tr_val`,
`tr_tier1A` (320 codes), `tr_stand`, `tr_travel`, `tr_nscan`, `tr_tier1C`, `tr_tier1A8`, `tr_tier1D*`, `tr_blaster_*`,
`tr_snap*`, `tr_tier1B_*`, `tr_u5k`, `tr_sha`, `tr_full_*` (all 60 drops), `tr_cam`, `tr_jumptest`, `tr_killscan`,
`tr_sh39a`, `tr_shb`, `tr_sh39b` (each a `trials.jsonl`, one line per code; trial files
and logs in `extracted/levels/RRB-LMG-Q4G/scratch_spring/`).

Actor profile ids seen here (v3.0.3): 244 star, 95 Goomba, 47 icicle, 24 seesaw, 162 Dry Bones, 62 Bill blaster,
64 cannon, 48 spring on a track, 70 winged spring on a track, 49 P-switch, 60 Thwomp, 15 ON/OFF switch being hit,
36 note block bouncing, 42 ?-block being hit, 43 brick being destroyed, 37 donut falling, 8 lift, 67 and 68 Munchers
(68 the big one on a track over Mario's cell), 136 Bob-omb, 241 bumper, 266 door, 301 arrow sign, 23 one-way wall, 83 Mario.
