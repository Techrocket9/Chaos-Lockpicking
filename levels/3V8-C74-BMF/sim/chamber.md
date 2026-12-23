# The assembled chamber (chamber.h)

Started 2026-11-15. `chamber.h` runs one trial with every moving actor stepped by its part's model in the game's
frame order; `chamber_check.c` compares it with the game's dumps; `chamber_initgen.c` writes `chamber_init.h` (the
start states). [G] = the game's rule, [C] = this course; checked / seen / read as in the other notes.

    cc -O2 -ffp-contract=off -o extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_check levels/3V8-C74-BMF/sim/chamber_check.c -lm
    extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_check [-dumphit] <name> ...
    CHDBG=<serial> CHFROM=<update> ...   prints that actor, model against game, for 8 updates

## acc17 (2026-11-26): the visiting order of the casts, the opposite direction's slot, state 16's carried move, the claws compared, the crush tie, note blocks under a pushed-through record; the bump in states 12 and 16; the take's state test

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc17/` (`notes.md` the working record with every case, dump and number;
`base/` the tree before = run m39's model, `w/` this tree with solid.h's debug prints, `final4/` this tree). New in the tools (`tools/`):
`jt.c` + `judge.py` (a trial-server live log against the model, read directly: deaths, knock-outs, bitwise first
difference, **and the two claws' hands**, which no earlier compare looked at; a hash of the model's compared path so a
trial once exact can be rechecked without its live log), `big.py` (thousands of traced trials from one boot, judged as
they come, the live logs of exact trials deleted), `cand.sh` (every trial `check_candidate.py` ever ran in the trial
server, `runs/cand_*_trace`: 2,367 game trials with live logs, 1,908 of them with four or five counted: the busy trials
the search is after), `dumps.sh`. Reference sets: `runs/acc17m1_trace` + `acc17g11` / `g12` (846 fresh unselected, 11 to
16 blocks), the held-out `runs/acc17h1*_trace` (2,296; only the trials that were not exact under the base model keep
their live logs: the others are checked by path hash, `simwork/acc17/sets/*.judged.txt`).

1. **State 16 still takes the carried part of the move** [G] (`BOB_HELD_CARRY` bob.h, `ITEM_HELD_CARRY` item.h, items and
   coins): main+0x1290e30 (decomp303/01290e30.c l. 92-264) adds the ground's step and the kept sideways speed +0x320 to
   x (and the y parts) BEFORE its test `state != 0x10`; only the speed part is skipped. An actor a claw has let go stays
   in state 16 until it lands (+0x524 & 0x1400390 clear), and if it leaves a moving top meanwhile it moves by +0x320.
   Dumped: 2be1580000@108 Bob-omb 225 at 2,973 (+0x320 -1.4, -1.3), 19b9c0b000 P-switch 148 at 3,253 (-0.45).
2. **The casts meet the actors' shapes in the game's order** [G] (`SOLID_BOX_RANK`, `SOLID_CAST_ORDER`, `SOLID_PREV_RANK`,
   `SOLID_TIE_EXACT 0`, solid.h): (a) a box's place in a cell's list is its own owner's rank (it was looked up through the
   owner's top, which a P-switch with its box on does not list: such boxes came first of all); (b) the head cast and the
   side casts take the boxes that hit, and the carriers' sides, in the visiting order (first searched cell, then the
   cell's list), with main+0xe212b0 in full for the side's slot 2 (`solid_side_prefer`: a box, priority 9, over a
   carrier's side, 4, within the tolerance); (c) owners that have not updated yet in this frame are in the lists in
   LAST frame's order (`SolidTop.pupd` / `SolidBox.pupd`, `Trial.car_prank`); (d) with the order right the game's
   tolerance (1.1920929e-07 on the squared distance) is used: acc16's two counter-examples (27ebec0001@88,
   1f3db90800@88) hold. Read: main+0xe265e0 / main+0xe26430 (the append at the tail in the owner's update), main+0xe212b0.
   Dumped: 11c8421040@11 P-switch 158 at 2,617 (feet on 160's top and 166's box at one height: the game's record is
   160's), 2e4c780081@100 Bob-omb 221 at 3,404 (right record on P-switch 154's box, not on carrier 260's face 0.0003
   behind it), 2f91002001@7 (spring 229's feet on 150, so its head bump runs down 150 -> 152 -> 156 -> 164).
3. **The side throw before the note blocks' touches** [G] (`CH_LAUNCH_FIRST`, bob.h `bob_collide_q0` / `_q1`): the carrier's
   side throws in the side casts (wall callback), the note blocks' callbacks run at the end of the final feet cast, so
   a hold set there survives the throw. Dumped: 2731be0080 Bob-omb 225 at 3,295 (+0x658 0x4200b, +0x524 0x100008).
4. **A coin squashed in a claw** [G] (`CH_COIN_DEAD`, `CH_COIN_HELD_CRUSH`, chamber.h): like a dead Bob-omb or a crushed
   item it is a state-4 actor for one more update: the claw's second half follows it on the death frame and the claw
   lets go on the next with the cooldown (+0x608 = 30); and a held coin is crush-tested at the flip like every other
   actor (the test is in the post-move part that state 16 does not skip). `Trial.coin_born` < 0 = minus the death frame.
   Dumped: 1dda208000@3 claw 228 / coin at 3,122 (+0x5d4 1, then +0x608 29), 1b65500880 at 4,281; seen 1a5a004120@6 at
   4,931. Both were found by the claws' compare: the deaths went wrong only at the claw's next take, 100 updates on.
5. **Spring 238's stuck bit** (`SOLID_OSTK_238`): the owners' stuck words (acc14) index by serial - 108 in four words;
   238 was out of range, so nothing resting on a stuck claw spring 238 was freed. Dumped: 334e600208@104 P-switch 166 at
   4,333.
6. **The hit boxes' first test is inclusive** [G] (`HIT_EDGE_INCL`, hit.h `hit_overlap`): main+0xe28e20 (decomp303
   00e28e20.c l. 49-77) returns 0 only for b.x0 > a.x1 or b.x1 < a.x0 (and y); with edges exactly equal the centres
   ((x0 + x1) * 0.5 in float32) can still be less than the half sizes apart. Dumped: 3894f0001c@100 springs 229 / 114 at
   2,427 (+0x17a4 -+3.05e-6).
7. **The opposite direction's slot** [G, the vertical pair only] (`SOLID_OPP_PASS`, solid.h `solid_opp_pass`,
   `SolidSlotSet`): the end of main+0xe1cd80 (decomp303
   00e1cd80.c l. 343-467, the path of version level >= 5) and main+0xe214e0: after a cast has chosen its slot, when the
   opposite direction's chosen record is valid with +3, each of the two takes its record from the slots at or above the
   other's chosen slot (when it has one there). The opposite's records are those of its last cast in the SAME query (a
   cast clears only its own slots); at a query's first feet cast the head has none (`SOLID_OPP_STALE` 0: a first port
   used the last update's head records there and the held-out set showed that wrong, 33d6280080@104 spring 238 at 4,932;
   inferred from that trial: the start of main+0xe19390 was not read for it). The chamber's shapes are in slots 2
   (actors), 3 (a note block's own box) and 5 (tiles), so before the flip the rule cannot act; after it the coin blocks
   make it act. The feet and head casts are now "scan" (the slots' records and the choice) and "take" (the chosen
   record's result) with the pass between.
   **Not ported: the same for the right / left pair** (it needs tiles on both sides: the 16 px gap between the left
   wall and the coin column x 64..80 after the flip). Dumped: 2592b80400@108 Bob-omb 223 at 4,950 (feet records in
   slots 2 and 5, head's last in 5: the game's chosen feet slot is 5). Cured the model's false late deaths at y 1,504.1
   / 1,472.1 between two coin blocks (1fc3400302, 2a7e108000@108, 2c321a0010@6).
8. **The crush query's tie** [G] (`CH_CRUSHQ_TIE`, chamber.h `ch_crush_tie`): main+0xe2d2e0 / 0xe2d600 / 0xe2d920: cells in
   x then y order, each cell's list from its head, every listed shape in every cell; of records at one distance (within
   1.1920929e-07) and of one kind the last visited stays (the angle term is only written by a tie and starts at 0). A
   cell lists the course's tiles before the actors' shapes, so a coin tied with an actor's box loses when the box is
   listed in the coin's cell or a later one. The model refused these trials (`CH_GU_CRUSHQ`, about 0.3% of all, at the
   flip); it now decides coin-against-box ties of one record kind and refuses only the rest (a carrier's side or a
   static shape tied with the coin, mixed kinds). Dumped: 03cf342100@100 spring 143 at 4,931 (inside coin (23, 86) and
   inside P-switch 170's box: not crushed; 170 is). All five give-ups of the fresh sets (03cf342100, 341fb00600,
   1df2150000, 1119b08600, 0c7fe80840) are exact to the end with it.
9. **Note blocks under a record that is not on the floor line** [G] (`SOLID_GNOTE`, `SOLID_NBOX_TOUCH`, `SOLID_GROW_TILE`):
   (a) +0x658 bit 3 is "the ground's kind is 0x1b" (main+0x1079e20 step 3): set for a chosen feet record on a note
   block's own box or on a note tile's box (the model always cleared it); with it the move's extra fall runs and
   SideBound's landing rule does not; (b) a note block's own box hit by the final feet cast is touched whether chosen
   or not (when the tile loop has not handled that tile already); (c) a chosen record on a tile's box that is not on its
   top face (inside, pushed through) names that tile's row for the touches. Dumped: 379fe80002@88 coin 604 at 4,830 ..
   4,833 (+0x658 0x10b, then 9; block 5 made by the pushed-through record). Also cured acc16's open 2e7a2840a0 (2,932).

10. **The riders that keep a claw from taking an item** [G] (`CH_SRODE_LINK`, chamber.h ch_frame): +0x530 bit 5 comes from
   the shapes' rider lists, and a mover is in a list only when its last query linked it: not a stuck query, not a
   pushed-through feet record (main+0xe19390 l. 1570-1690, condition 1), and with the move condition (`item_feet_link`).
   The model counted every spring or boxed P-switch whose feet record named the item. Dumped: 3e67780400@92 (claw spring
   238, stuck, pushed-through feet record on P-switch 150: claw 237 takes 150 at 2,936). Also cured acc16's open
   3372101001@108 (3,956).

11. **A spring's launch keeps its speed through the head hit** [G] (`ITEM_LAUNCH_KEEP`, item.h `item_head_rider_keep`,
   `Item.cfc21` in padding): main+0x1079e20's exception (no head flags, vy kept, when the head record's owner stands on
   the actor) is taken for vy + ride step > 6 OR +0xcfc bit 21, which the spring's launch main+0x128c950 sets and the
   update's end clears (the bit was taken as never set). Dumped: 2f4db80060@92 P-switch 178 at 4,849.

12. **The take tests the candidate's state again** [G] (`CLAW_TAKE_STATE`, claw.h `claw_update`): main+0x13e87c0 calls the
   component's "can it be taken" before it takes, and main+0x10bf3c0 (l. 23-28) answers no for state 4 or 0x10; the
   model applied that only in the hit phase. A Bob-omb knocked out by a blast in the hit phase that made it a claw's
   candidate was taken on the next update and dropped one later with the cooldown. Found in the held-out set (after it
   was read): 1b0fd00042@100, claw 237 / Bob-omb 222 at 3,861 / 3,862; live log only, no dump.

13. **A breaking coin block bumps a thrown or a held Bob-omb too** [G] (`BOB_BUMP_S12`, `BOB_BUMP_S16`, bob.h; the touch
   test in ch_bob_update no longer asks for state 0): main+0x128f500, main+0x123bd20 and main+0x123aca0 read in full
   (bob.md "acc17"): for reaction 4 the actor goes to state 0 from any state but 0 and 6, then state 0's hit runs: the
   same throw (1.5 sideways, 3 up, fuse lit) as in state 0. The state's own handler is asked first only when +0x6a8
   has the attack's bit, which is set where a fuse is lit: **a LIT Bob-omb in state 12 or 16 is not ported** (left
   alone, as before). A held Bob-omb leaves the hand (the claw follows it on that update and lets go on the next).
   This was the largest class of late differences (updates 4,932 to 4,934, right after the flip's blocks break):
   00aa7a0240@111, 0601d00230@10, 00e9d20101@108, 35dad88090@88, 174ad80000@108 and the held-out 3a56700002@104,
   15a5fc0000@100, 1b86986100@100, 3072b01600@104 are exact to 4,960 with it. Ported after the held-out set was read.

Cost: 100 trials at 15 blocks (acc15's bench.in, search flags) 2.14 s -> 2.30 s of CPU on the Mac (+7%: about 3% the
visiting order, 3% the slot sets); sizeof(Trial) unchanged (26,408: `Trial.car_prank` and `Item.cfc21` are in
padding); solid.h's SolidRec is 24 bytes (was 44); a query's stack frame is larger (the slot sets and the memo of
scans: about 2 KB; not tried on the GPU). The headers build as C and as C++17 (chsearch.cu with clang++ -std=c++17 gives
the C build's results on 443 inputs).

**Results** (game = the trial server's live logs; "exact" = every counted death at the game's update and place /
every knock-out at the game's update / every Bob-omb, item and loose coin bitwise in x and y on every update to 4,960 /
both claws' hands bitwise; base = the tree before this round = run m39's model):

| set | trials | base: deaths, knock-outs, bitwise, claws | this tree |
|---|---|---|---|
| held-out, 11 to 16 blocks (`runs/acc17h1a/b/c_trace`; 700 / 700 / 600 at 11 / 12 / 13 blocks in the search's spring mix, 100 each at 14, 15, 16), as rated blind with the tree frozen before it was read (w9: items 1 to 11 with item 7's stale records on) | 2,296 | 2,277, 2,287, 2,250, 2,274 | 2,292, 2,293, 2,285, 2,292 (deaths: 4 wrong, 95% bound 0.40%) |
| the same set, this tree (item 7's `SOLID_OPP_STALE 0`, items 12 and 13 came from reading it: not blind) | 2,296 | | 2,293, 2,296, 2,291, 2,295 (deaths: 3 wrong, 95% bound 0.34%) |
| fresh development set, 11 to 16 blocks (`runs/acc17m1`, `g11`, `g12`) | 846 | 841, 845, 825, 842 | 846, 846, 846, 846 (bound 0.35%) |
| every candidate check's trial (`runs/cand_*_trace`; 1,920 with four or five counted) | 2,381 | 2,363, 2,374, 2,356, 2,362 | 2,381, 2,381, 2,379, 2,381 |
| the same, four or five counted only | 1,920 | deaths 1,913, bitwise 1,907 | deaths 1,920, bitwise 1,918 |
| older fresh sets (acc16f10..13b, acc15f14..16) | 1,315 | 1,311, 1,312, 1,294, - | 1,315, 1,315, 1,315, 1,315 |
| played routes (bitwise to the end / deaths) | 343 | 338 / 340 | 343 / 343 |
| the thirteen older benchmark sets (meas.sh; deaths) | 12,836 | 12,817 | 12,831 (none lost, 14 gained; plain = zero-init = search-flag builds) |

Per block on the held-out set (deaths exact of trials, base -> this tree): 11: 695 -> 698 of 699; 12: 694 -> 698 of
699; 13: 597 -> 598 of 598; 14: 98 -> 100 of 100; 15: 96 -> 100 of 100; 16: 97 -> 99 of 100. The part checks (bob_check,
item_check, hit_check, coin_check, claw_check: 91 lines) are unchanged from acc16's, plain and zero-init. No trial that
was exact before changed its compared path on any of these sets (path hashes; the live logs of exact trials are not
kept), except 33d6280080@104 under the frozen tree w9, which is why item 7's stale records were switched off.

**Open (every mismatch known at the end of the round; all the sets' other trials are exact in deaths, knock-outs,
bitwise and claws):**
- Before the flip (all three in the held-out set, all piles at the left wall under the ceiling or on the floor's note
  block; live logs in `runs/acc17h1*_trace`; dumped at the end of the round, looked at once, nothing ported):
  - 1109db0004@108 (runs/acc17d22_trace, Bob-omb 221): the model's query at 3,538 is stuck and the Bob-omb is squashed
    at (65.24, 1555.04) between the rising P-switch 180 and the ceiling. The game's query at 3,538 is not stuck: left
    record in slot 5 on a tile face at x 64 (place 71.9), feet record on P-switch 166 (not proper, place y 1566.47),
    +0x2b8 0xa00000b: the Bob-omb is moved to (71.9, 1566.47), stands on 166 at 1574 on 3,539, and dies 20 updates
    later at (89.03, 1552.1). Deaths wrong.
  - 2fcf780008@88 (runs/acc17d23_trace, spring 229 and P-switches 150, 170, 172): at 4,419 the game's spring takes a
    proper right record on P-switch 160 (place x 59.584) and the ceiling's head record (place y 1555.5); the model's
    query is stuck and leaves it at (56, 1550.94); three P-switches differ on the same update. Deaths wrong.
  - 3c72e80000@104 (runs/acc17d21_trace, Bob-ombs 224 and 225, thrown, stuck (bit 38) in P-switch 150 against the left
    wall on the floor's note block): the game's feet cast first has a record on the note tile's box at 4,521 (slot 5,
    proper; the chosen slot stays 2, P-switch 150's shape, not proper); the block's own box (slot 3) is in 4,522's
    records and +0x658 has bit 3 from 4,522 (0x400300710b). The model starts the block at 4,522 and has bit 3 from
    4,523: one update late, so the thrown state's ground bounce (x0.8, needs (+0x658 & 0xd) == 1) runs once more
    (vx 0.4804 against the game's 0.6005 at 4,523). Deaths wrong under this tree, right by luck under m39's.
- After the flip: 1f4ff00040@92 (4,937: Bob-omb 222 in the 16 px gap between the left wall and the coin column, the
  game's x 56 = pushed from both sides, the model's 55.9: the right / left pair of item 7, not ported);
  3cd7300200@100 (4,942) and 0e98400206@112 / @115 (4,944): a loose coin's x after the flip, 0.07 to 0.14 off.
- Not the game's rule, or inferred: the side pair of item 7 and that the opposite's records are not valid at a query's
  start (item 7, from one trial); ch_crush_tie's refused kinds; a lit Bob-omb bumped in state 12 or 16 and +0x532 bit 3
  (item 13); tile 22's right wall in acc16's facing rule; comp+0x34 = 30 for the coin (acc15).

## acc16 (2026-11-25): point side sensors, the P-switches' facing after the fork, contact handles, ties, the one-way margin

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc16/` (`notes.md` the working record; `base/` the tree before = run m38's
model, `final/` this tree). New reference sets in the trial server at name@(152 - 4n), fresh and unselected, springs 2, 3,
1, 0 in turn, the rest P-switches (`tools/gen.py`): `runs/acc16f10`, `f11`, `f12`, `f13` (120 each), `f12b`, `f13b` (160).
Tools: `tools/bw.sh` (every trial of a set bitwise against the model, acc15's pcmp), `tools/dbg.c` (one frame with
solid.h's debug prints: build with -DSOLID_DEBUG, the prints were removed from the installed solid.h), `tools/irec.py`
(an actor's collision core from a dump of len 0x8000: records of the four sensors, +0x2b8 / +0x2bc, contact handles).
**Collision cores (v3.0.3), for dumps:** P-switch actor +0x28f0, spring +0x2960, Bob-omb +0x1e40, coin +0x2188 (find
one: the u64 at core+0x188 is the actor, core+0x2a0 points at its place); records at core+0x3e8 + 0x188 * dir + 0x38 *
slot (dir 0 right, 1 left, 2 head, 3 feet; +0 valid, +1 on the face, +2 proper, +3, +0xc hit, +0x14 place, +0x28
shape), chosen slots core+0x3c4.., contact handles core+0x330.. (u64, the owner's +0x30). memtrace's u16 length wraps
at 0x10000: use 0x8000.

1. **A point side sensor takes the plain box test** [G] (`SOLID_POINT_SIDE`, solid.h): main+0xe2e770 sends a sensor whose
   +0 - +4 is within -+1e-5 to the box's +0x90 (main+0xe31dc0 -> 0xe31e40, `solid_box_ray`: proper only from at or
   behind the face's previous place) instead of +0x98 (main+0xe32260, 4 px allowance). The coin's sides are points
   ({8, 8, -+6}); the model had this for a point head only. Dumped (2731be0080@96, coin core): the left record on
   P-switch 156's face has +2 = 0, so the pinched coin goes to the mean (289.3278). Cured 9 of acc15's coin failures in
   the played runs (2731be0080, 1398990011, 02bf1c4040, 207ea80016, 389d480860, 299e600030, 299e600810, 347c6000b0,
   21e1f01801).
2. **The P-switches' facing after the fork** [G] (`CH_PDIR_NEIGH`, chamber.h `ch_pswitch_facing`): on its row (rows
   2,197 .. 2,200) a P-switch records the neighbouring chosen P-switches' boxes as walls (+0x658 bits 12 / 13, bit 14
   facing it) and turns each update after bit 14; in 2,200 the boxes go off in update order (tile x ascending), so only
   the right neighbour is seen. ch_item_dir is the 2,197 row of the all-hit base. Dumped (1cf578c004@88, all items
   2,197 .. 2,612): every chosen P-switch's facing in rows 2,201 .. 2,203 agrees. This was acc15's "x stall"
   (1cf578c004, 21fba68000: a P-switch turned against a neighbour and lost its kept speed). Tile 22's right wall from
   2,199 is assumed as tile 4's left (not seen). Also right for the played route (21fba68000).
3. **A pushed-through feet record writes no contact handle** [G] (`ITEM_PT_NOOWNER`, item.h `item_contact_owner`):
   main+0xe20230 refuses records with +1 or +3 clear. Dumped (377c180000@104): P-switch 160's feet handle 0 after it was
   pushed through out of 152's box, so 152's head meets 160's box.
4. **Bit 23 before the stuck owner** [G] (`ITEM_HDEC_FIRST`): main+0xe207b0 lets a mover test an owner's shapes when the
   owner core's +0x2ba bit 7 (= +0x2b8 bit 23) is set, before looking at its contact handles; the model returned a
   stuck item's kept owner first. Dumped (11fe290080@100: 181 stuck with bit 23, handle 168). Cured 11fe290080,
   3661b00414, 3978e06010 (played).
5. **Ties between two boxes in a head or side cast** [G, with an approximation] (`SOLID_HEAD_TIE`, `SOLID_SIDE_TIE`,
   `SOLID_TIE_EXACT`): at an equal distance from E (e.g. two pushed-through records, both 8 back) main+0xe212b0 keeps the
   old record unless the new shape's owner owned last update's chosen record in that direction. Item.hown ->
   SolidSensors.head_last; side_last[d] = -(1000 + owner) after a box record (items, coins, Bob-ombs). Dumped:
   0d57b00022@100, 39f4a80000@104 (spring under the one-way ceiling pushed 8 the wrong way; also 1bfbb80800@88),
   29e1181000@112 (Bob-omb 222's left sensor on 150 / 158, no squeeze). **Not the game's in one corner:** the game's
   tolerance is 1.1920929e-07 on the squared distance and then the grid cell's list order decides, which is not read;
   with the tolerance and the model's list order 27ebec0001@88 and 1f3db90800@88 break, so the rule applies only at
   exactly equal places (older behaviour otherwise).
6. **The one-way ceiling's margin needs last update's head record on that one-way shape (or none)** [G] (`ITEM_OWM_SHAPE`):
   +0x658 bit 25 is also set for a head record on an actor's box; Item.hown > 0 now refuses the margin (main+0xe2b3c0
   case 2). 3445d80448@100 spring 238 at 3,574. Bob-ombs unchanged.

RESULTS (deaths of the parachute Bob-ombs exact, fresh unselected trial-server sets at name@(152 - 4n); base = m38)

| set | base | final |
|---|---|---|
| 10 blocks (120 + 160) | 119 + 160 (coin 107/108, coin-free 172/172) | 120 + 160 |
| 11 blocks (120) | 119 (51/52, 68/68) | 120 |
| 12 blocks (118 + 159) | 117 + 157 (coin 137/140, coin-free 137/137) | 118 + 159 |
| 13 blocks (120 + 160) | 120 + 159 (coin 133/134, coin-free 146/146) | 120 + 160 |
| 10 to 13 together (957) | 951 (99.37%): coin 428/434, coin-free 523/523 | 957 (100%) |
| acc15's fresh 14 / 15 / 16 (120 / 120 / 118) | 118 / 116 / 115 | 119 / 118 / 117 |
| played plain routes (343, all coin candidates) | 337 | 340 |

Bitwise to the trial's end (every Bob-omb, item and coin, x and y): 10 / 10b / 11 / 12 / 12b / 13 / 13b blocks
118 / 156 / 113 / 115 / 153 / 115 / 154 -> 120 / 157 / 116 / 119 / 157 / 120 / 159 (of 120 / 160 / 120 / 120 / 160 / 120 / 160); acc15's 14 / 15 / 16: 114 / 109 / 109 -> 118 / 116 / 117;
played 324 -> 338 of 343. Older sets (trial server, k = 0; `tools/meas.sh`, plain = zero-init = search flags per trial on
every set, no trial lost anywhere): first 5,000 4955 -> 4955; 3+ 2995 -> 2999; 6-10 1000; 9 300; 10 300; 10b 599; n9 595 ->
597; n11 597 -> 598; s11 297 -> 298; s13 295 -> 299; s12 293 -> 296; s14 295 -> 296; s16 289 -> 296 (3ba3090001 still
lost, as acc15). Cost: none measurable (100 trials at 15 blocks 2.23 .. 2.31 s
both); sizeof(Trial) unchanged (no new fields; SolidSensors.head_last is per query).

**Open (first differences now):** 0a6ff80010 (3,804: a thrown item rising with another, x 0.03), 35d6381008 (3,008, x
1 ulp), 1eefd00002 (4,205: feet on two tops at one height, ride), 3e67780400 (2,936: claw spring 238 stuck under a pile
lifts P-switch 150), 1f9f682100 (2,587), 3372101001 (3,956: a claw takes an item that rides a thrown one: one frame),
2e7a2840a0 (2,932: a coin in SideBound inside a P-switch's box that just went on), 3559992004 (4,714: a rising thrown
item rides a box), 2f4db80060 (4,850), after the flip only: 00e9d20101, 174ad80000, 35dad88090, 39dfb10800, 2e8fa80002,
238fa00181, 25dae31000, 3314f84018; model give-ups at 4,931 (1df2150000, 1119b08600, 0c7fe80840). The order-pairs list
(CH_ORDP 16) still overflows: 26 / 59 / 86 / 96 / 100 / 100 / 100 % of trials at 10 .. 16 blocks (not read by chsearch).

## acc15 (2026-11-23): the plain route's generator state is 152 - 4n; acc14's five fixes installed; coins forget their claw; the ride before the state; two P-switches at one place

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc15/` (`notes.md` has the working record, `base/` the tree before, `m/`
the tree after). Tools there: `tools/prep.py` + `pcmp.c` (the model against a played run's live log, bitwise, every
update; `prep_ts.py` for a trial-server log), `sdump.c` / `rdump.py` / `col.py` / `mdump.py` (model, live log, both side
by side, a memory dump), `coinidx.py` / `rngpos.py` (where the gameplay generator is in the stream of CH_RNG0), `dth.c`
+ `dcmp.py` (deaths against played runs), `fcmp.py` + `fdiff.sh` (a trial-server set at name@k), `meas.sh` (every
older set, plain = zero-init = search flags).

1. **The plain route's state is k = 152 - 4n** [G, checked] (`chsearch.cu` `k_plain`, `CH_KPLAIN0`; it was 46 - 4n).
   46 - 4n is where the generator is at the fork (2,197) relative to CH_RNG0, as measured on 2026-11-17. But CH_RNG0 is
   the trial server's state 106 draws *after* its fork: every trial and every played run makes 105 draws at
   main+0x128712c/184/1ac (three per actor made from 2,258 to 2,314) and one at main+0x15f2520 on 2,329 (Mario lands
   in the cell) before a coin can draw. So a played plain route with n blocks is the model's (and the trial server's
   name@) 152 - 4n; the all-hit boot itself is 0. Evidence: (a) `coinidx.py` on the 262 played runs with a coin landing
   (12 to 15 blocks): the first coin draw is at 152 - 4n in every one; (b) rng.bin of a played 14-block run
   (223f384042): fork -10, 106 draws, first coin draw 96; of `runs/full23_27b8000006` (10 blocks): fork 6, first coin
   draw 112; (c) the trial server at name@(152 - 4n) gives the played deaths on 8 of 8 candidates the old rule had
   wrong (`runs/acc15a_trace`); (d) the 320 played runs, same model: deaths exact on 223 at 46 - 4n, on 308 at 152 - 4n.
   The 10-block confirmations of 46 - 4n (27b8000006, 2991a00012, 214e604002) give the same deaths at 6 and at 112.
2. **acc14's five fixes are in the tree now** (the note block's own box `SOLID_NOTE_BOX`, the record choice by
   core+0x308 `SOLID_REF308`, the carrier sides' cells `SOLID_SIDE_NOWM` / `SOLID_SIDE_SPAN`, the owners' stuck bit
   `SOLID_OWNER_STUCK`, a stuck item keeps its contact owner `ITEM_STUCK_OWNER`): they had never been installed (acc14
   was stopped first). Their record: `simwork/acc14/notes_chamber.md`. Merged onto the late model by patch; three
   hunks placed by hand.
3. **A loose coin forgets its last claw** [G] (`CH_COIN_FORGET`, end of ch_coin_update): the coin's vtable
   (main+0x2930180) slot +0x58 is the enemy's main+0x128b250, which calls main+0xd85220 for any actor whose carry
   component has +0x18 set (decomp303/0128b250.c l. 139-143). chamber.h called `claw_item_forget` for items and
   Bob-ombs only, so a coin a claw had let go was never taken by that claw again. 33d5ac0088 3,010, 257e480a04 3,999,
   27381d0001 3,353 (played runs) bitwise exact to the end after it. comp+0x34 = 30 for the coin: the items' value,
   not read in a dump.
4. **The ride step is added before the state's execute** [G] (`BOB_RIDE_PROLOGUE`, bob.h bob_step_pre): it is in the
   prologue main+0x8d7c70 (bob.md "Order of one enemy update"); the model added it after the state switch. Only the
   parachute state's execute writes x and y, so only a Bob-omb that is still in the parachute state on a ground that
   moves shows it, in the last place: 21d9e83400, 221 at 2,560 (217.866211 against 217.866196).
5. **Two P-switches at one place under a ceiling are deleted** [G] (`CH_PDUP`, `ch_pswitch_dup` after ch_hit_apply,
   `ChItem.pdel`): the P-switch's hit callback main+0x13ea980 -> main+0x135dc20 (read in full, decomp303/0135dc20.c;
   the conditions are in the comment above ch_pswitch_dup). Dumped: `runs/acc15d1_trace/03f5f80008@96.mem`, P-switches
   162 and 176 at (56, 1558): +0x52 = 1 in both in the row of 3,390, no update after. This was the piles under the
   one-way ceiling at the left wall: three of the five real failures of the fresh 14-block set, all bitwise exact to
   the end after it.

RESULTS (deaths of the parachute Bob-ombs exact; base = the tree before = run m37's model)

| set | base | now |
|---|---|---|
| played plain routes, candidates of 12 to 15 blocks, all with a coin (320) | 223 at 46 - 4n; 308 at 152 - 4n | 314 (98.1%) |
| fresh, unselected, trial server at name@(152 - 4n), 1 to 3 springs: 14 blocks (120) | 114 (95.0%): coin 57/63, coin-free 57/57 | 118 (98.3%): 61/63, 57/57 |
| 15 blocks (120) | 111 (92.5%): 66/70, 45/50 | 116 (96.7%): 67/70, 49/50 |
| 16 blocks (118; two trials gave no result) | 109 (92.4%): 59/66, 50/52 | 115 (97.5%): 63/66, 52/52 |
| the older sets (trial server, k = 0): first 5,000 / 3+ deaths 3,000 / 6 to 10 blocks 1,000 | 4951 / 2994 / 1000 | 4955 / 2995 / 1000 |
| 9 blocks 300, 10 blocks 300, 10b 599, n9 599, n11 599 | 300 / 300 / 599 / 595 / 596 | 300 / 300 / 599 / 595 / 597 |
| s11 299, s13 300 (acc14's) | 294 / 290 | 297 / 295 |
| s12 300, s14 300, s16 300 (acc13's: 2 + 10, 3 + 11, 4 + 12) | 290 / 290 / 281 (97.0 / 96.7 / 94.0%) | 293 / 295 / 289 (98.0 / 98.3 / 96.7%) |

No trial of any older set is lost except 3ba3090001 (s12), which acc14's owners' stuck rule loses (acc14's own count had
it): the tree before had its deaths right while differing bitwise from 3,912; now it is bitwise exact to 4,411 (a
P-switch pushed sideways under the ceiling) and its deaths are wrong. bob_check, item_check, hit_check, coin_check,
claw_check (`tools/tests.sh`): output identical to the tree before. chsearch.cu builds as C++17 (clang++). Cost: about
12% more CPU time a trial at 15 blocks (2.21 -> 2.48 s for 100 trials, search flags), nearly all of it acc14's part;
sizeof(Trial) 26,400 -> 26,408 (BobBlocks.out), sizeof(ChItem) unchanged. Not run on the GPU (no access this round).

**Open (first differences now):**
- coins moved sideways by item boxes: 2731be0080 2,896 (pinched between P-switches 154 and 156: the game takes the
  mean of the two sides' places with the deep side worth exactly 8: 289.33, then 288; the model takes the left side
  only: 294), 1398990011 4,112 (just put down by a claw flush against one P-switch and 0.1 inside another: the game
  does not move it), 02bf1c4040 4,579, 207ea80016 3,393, 389d480860 3,368; a coin landing on a carrier's top beside
  a stack (299e600030, 299e600810 3,707); 2e7a2840a0 2,932, 347c6000b0 3,609; 21e1f01801 3,163 (a coin made between
  two P-switches dies in its first update in the game).
- piles against the right wall on a carrier: 0c58d80824 3,141 (every member 8 px left and 0.1875 lower in the game),
  2cfee80080 2,768; other piles: 3978e06010 4,089, 3661b00414 4,914 (the owners' stuck rule frees one the game keeps),
  0cefea0010 3,912.
- 3e67780400 2,936: spring 238 starts lifting P-switch 150 (y + 0.0073, then 4.29 a update) in the game, not in the
  model; 1eefd00002 4,205; 35f3c90000 2,825 (a claw's spring, y); 0a6ff80010 3,804 (a thrown item's x, 0.03).
- only after the flip: 238fa00181 4,931, 3314f84018 4,944, 25dae31000 4,948.
- ch_pswitch_dup: +0xd28 / +0xd67 (the callback's other branch) not read; other partners than a P-switch (vtable +0x5d0
  of a Bob-omb not read; a spring's answers 0).

## acc14 (2026-11-17; in the tree since acc15, 2026-11-23): the note block's own box, the record choice by core+0x308, the side shapes' cells, the owners' stuck bit

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc14/` (`snap` = the installed tree before this round = acc13's `w5`; `t4` =
this round; it was not installed then (the worker was stopped), acc15 merged it). Tools there: `tools/dbgc.c` (the model's loose coins per update), `tools/dbgb.c` (one Bob-omb),
`tools/dbgi.c` (items with their contact owner), `tools/tr.c` (inside one frame, chosen items after each actor's step, via
CH_TRACE), `tools/blk.c` (the note blocks' ages), `tools/livecmp.c/.py` (acc13's), `meas.sh <tag> <tree>` (the eight
benchmark sets plain / zero / hot, then the 12-, 14-, 16-block sets with coin split and knock-outs; ends ALL_END),
`ko.sh <tag> <tree>` (knock-outs of in9, in10, 10b, n9, n11; ends KO_END). Dumps: `runs/acc14d1_trace` (07bf880900,
profiles 75, 49, 36, 2,828..2,840), `acc14d2_trace` (2c321a0010@6, 136, 70, 2,938..2,944), `acc14d3_trace` (3acab00015,
49, 48, 3,905..3,911).

1. **A note block whose actor is out is the actor's box, not the tile** [G] (solid.h `SOLID_NOTE_BOX`, bob.h
   `bob_note_box_y` / `bob_note_box_touch`, chamber.h `ch_shapes_ix`; read: the binary's
   main+0xe1cd80 / 0xe19390 for the choice below; checked in `acc14d1`). The touch that makes the block's actor (profile
   36) takes the tile out of the course's map (its terrain shape gets a word every check passes) until Wait's enter at
   age 17 writes it back (main+0x138a2b0 -> 0x1388e20); the create gives the actor a class B box (-8, 0) .. (8, 16) about
   its position with the kind word 0x0810001b, slot 3 (the bound request stores 3 for a spawned block: dumped records
   slot 3, attribute 0x810001b, owner = the block), and the block's update re-places it at y = 1328 + the bound's offset
   (main+0x1387980). So a rider not held rides the box down (its feet record on the box, the ride step as for any box),
   and a feet record chosen on the box touches the block (registered and held, main+0x138ceb0 -> 0x1396470). The floor
   polyline at 1,344 stays, and keeps every record it shares with the box at rest (priority 13 against 3), so held
   riders and anything landing at the top are unchanged. Model: `BobBlocks.out` (tiles whose actor is out),
   `SolidTiles.nout` (their static boxes skipped), boxes listed for ages 1..16 with id `SOLID_NOTE_BOX_ID0` + tile x (a box
   made or set off earlier in the same frame is at rest and not listed). 07bf880900 coin 352 (2,834: on the box at
   1,336.32, held; 2,835 1,333.94; thrown 2,836) and 012bb2a100 exact to the end; 053900c202 (10b) two updates further
   (new first difference 3,924: the coin's speed after a touch on block 11 the update after it was made, not traced).
2. **A cast's records are chosen by their distance from core+0x308, the query's first place, in every cast of the
   query** [G] (solid.h `SOLID_REF308`, `SolidSensors.rx / ry` set by solid_query; read main+0xe1cd80 l. 305-322 and
   main+0xe19390 at LAB_00e1a150 and before the final pass). main+0xe212b0 keeps the farther place; core+0x308 is written
   once, at the first vertical pass, so the recast after a push and the final pass measure from the start, not from
   where the cast ran. 07bf880900 coin 352 at 2,834: pushed down 8 by a head record inside P-switch 154's box, its feet
   recast meets the floor polyline (place 1,343) and block 18's box (1,336.32): the box is farther from 1,344.
3. **A carrier side's grid cells: its face now widened by the margin, united with its face before (not widened)** [G]
   (solid.h `SOLID_SIDE_NOWM`, `SOLID_SIDE_SPAN`; read main+0xe2bfe0 in the decompile: each current segment's bounds pushed
   out by +0x3e0 in the sign of its normal, the previous segments' ends taken as they are; the model widened the union).
   2c321a0010@6 Bob-omb 224 at 2,942: carrier 258's right face at 164 (162.5 before) is in column 10 only; the
   Bob-omb's left sensor (159.04 .. 159.64) searches column 9: no record, no push (the model pushed it out to 171.9).
   Exact now to 4,940 (first difference 4,941, after the flip).
4. **The owners' stuck bit** [G] (solid.h `SOLID_OWNER_STUCK`, `SolidTiles.ostk`, chamber.h `ch_ostk_set`; read in the
   machine code by solid4, main+0xe19390 0xe1be28..0xe1bf64, not modelled until now): a mover found stuck is not stuck
   when one of its four chosen records' shapes has an owner whose own latest query was stuck (core+0x2bc bit 8; this
   frame's if it has updated, else last frame's). Owners with a core here: the items. 1db6180070 (P-switches 152, 158,
   170 stacked under the one-way ceiling, 3,897 / 3,898) exact to the end; 0973780029, 3d70e41020 exact.
5. **A stuck item keeps its contact owner** [G] (item.h `ITEM_STUCK_OWNER`, `Item.cown` in the old padding word,
   `item_contact_owner`, chamber.h `CH_OWNER_ON`): the handle words core+0x330.. (main+0xe207b0's contact owners) are
   written in the query's last step, which a stuck query skips (solid.md "acc12"). Dumped (`acc14d3`): P-switch 148,
   stuck from 3,906, keeps 174's handle while the model's on_id moved on. (It does not settle 3acab00015: there 148's
   core+0x2b8 bit 23 lets every mover test its shapes anyway; see "Open".)

RESULTS

Checks: plain = zero-init = search build (-DSOLID_HOT=1 -DSOLID_SKIP_SELF=1) per trial on every set; chamber.h compiles as
C++17 (acc13/cxx_check.cpp, with the search flags); tests.sh RESULTS_TESTS. sizeof(Trial) 26,312 -> 26,320 (BobBlocks.out,
4 bytes, and alignment); Item and Bob unchanged in size (Item.cown is the former padding `hown_pad`). No pointer is stored
in Trial: `SolidTiles.nout` / `.ostk` point at Trial's BobBlocks.out and at a per-frame array on ch_frame's stack.

**Open (first differences with t4):**
- 3acab00015 (14 blocks) 3,910: P-switch 174 at y 1,557.6 beside stuck P-switch 148 (both at x ~77, under the ceiling):
  the game's 174 records nothing at all (dump: no record in any direction), the model's right sensor, 15.6 px inside
  148's box, takes a pushed-through record and moves 174 by -8. 148's box shape +0x2e0 is 0 at 3,906..3,908 (not in the
  grid: its +0xd29 counter 3, 2, 1) and back at 3,909 (6, then 2): what keeps 174 from recording it at 3,910 is not
  found (main+0xe207b0 passes it: 148's bit 23 is set).
- 26cdd00013 (14) 4,425: spring 116 (stuck at 4,424) is freed by the owners' rule in the model and drops 8 onto 174;
  the game keeps it at 1,555.5. Which of its chosen records' owners is stuck in the game: not dumped.
- 053900c202 (10b) 3,924: see 1.
- 344f580901 (14) 3,420, 3667e02502 (16) 4,429, 3ca5d94048 (16) 3,583: stacks under the ceiling, not traced; right-wall
  stacks 1b95f4004c 3,566, 2f3b880832 3,247, 0becd01204 4,270; 065df50001 3,949 (as acc13).
- 1001351000 4,373 (P-switch 132 pushed 6.8 px: unchanged), 002a1e0201, 0601220849, 0c61080148, 2701001a04,
  0584e300a0 (unchanged first differences); 020cc02694 and 02ca040b90 are exact in the live comparison now.

## acc13, fourth part (2026-11-17): larger inputs (12, 14, 16 blocks); the stack bump's depth bound removed

`w5` = the installed pre-late model (ad13070's headers) + this part. (The late-death part, acc13's third part, is parked
in `simwork/late_parked/` and `acc13/w3`, `acc13/fix1` until the GPU build's illegal memory access is understood; its
notes are in acc13/w3/chamber.md. A CPU hunt with ASan + UBSan (integer, float-cast-overflow, implicit-conversion,
local-bounds, nullability, stack-use-after-return) over the crashing warp's 32 inputs, 2,000 random 10-block inputs and
the long 9-block set, also with every trial forced to 5,476, found nothing but intended unsigned wraparound.)

New reference sets in the trial server (standard length, live logs, generator at the trial server's state;
`acc13/tools/mknames2.py <springs> <P-switches> 300 <seed>`): **`runs/acc13s12_trace`** (2 springs + 10 P-switches, seed
13212), **`runs/acc13s14_trace`** (3 + 11, seed 13314), **`runs/acc13s16_trace`** (4 + 12, seed 13416); input lines
`acc13/in_s1x.txt`, coin flags `acc13/coins_s1x.txt`, measurement `acc13/meas_w5.sh`.

**The fix** (read in the machine code): `ch_stack_bump` (main+0xd81e60, a head bump passed down the chain of feet
owners) stopped after 8 owners, a bound of the model's; the game's loop has no count. With 10 or more P-switches, stacks
of 10 under the ceiling are common (1bd1b40012, 2a71d84084 at 14 blocks): now CH_NITEM + 2.

| Set (300; game failures) | installed (ad13070): deaths exact | coin / coin-free | knock-outs | **w5** | coin / coin-free | knock-outs |
|---|---|---|---|---|---|---|
| 12 blocks, 2 + 10 (1 model give-up) | 288 / 299 (96.3%) | 136/142 / 152/158 | 292/300 | **290 / 299 (97.0%)** | 136/142 / 154/158 | 292/300 |
| 14 blocks, 3 + 11 | 286 / 300 (95.3%) | 128/136 / 158/164 | 293/300 | **290 / 300 (96.7%)** | 131/136 / 159/164 | 296/300 |
| 16 blocks, 4 + 12 (1 model give-up) | 273 / 299 (91.3%) | 136/149 / 137/151 | 291/300 | **281 / 299 (94.0%)** | 140/149 / 141/151 | 291/300 |

(For comparison: 99.3% at 9 blocks, 99.5% at 11. Plain = zero-init = search build on all three sets.)

The eight benchmark sets (first 5,000, 3+, 6-10, in9, in10, 10b, new 9, new 11): per trial identical to the installed
model (4951 / 2995 / 1000 / 300 / 300 / 599 / 595 / 596); plain = zero-init = search build on all; tests.sh identical.

**Limits at this size** (acc13/tools/limits.c): CH_NITEM 40 (at most 18 used), loose coins (at most 6, every one with a
rider bit), CH_MAXSH 48, CH_MAXPAIR, CH_MAXEV: not reached; give-ups 2 in 900 (CH_GU_CRUSHQ, the crush query's tie, e.g.
04fbf1010c); the order-pairs list (CH_ORDP 16) overflows in every trial (trial_order_pairs returns -1).

**Open at this size, by kind of first difference:**
- Items piled under the one-way ceiling (rows 98, 99; y 1,545 .. 1,558), squeezed and pushed sideways: 1db6180070 (3,898:
  P-switches 152, 158, 170 stacked 10 px apart at x 72 between springs at 56 and 88; the game pushes 170 to 80, the model
  to 64: a tie at equal centres), 3acab00015, 26cdd00013, 344f580901, 0973780029, 3d70e41020; at 16 blocks 0b7ab901a0,
  0e4ff01640, 278ef081a0, 2a97ba8006, 3667e02502, 3ca5d94048, 3e56b00c28. Stacks at the right wall (x 376): 1b95f4004c,
  2f3b880832, 0becd01204. 065df50001 (3,949: a 6-high stack, the game's bottom P-switch keeps vy 0.525).
- **A loose coin on a bouncing note block** (the two survey candidates the game refuted, 07bf880900 at 14 blocks and
  012bb2a100 at 12, and 053900c202 of acc12): 07bf880900's coin 352 is born at (296, 1344) on 2,831 on note block 18,
  whose bounce actor (profile 36) moves down from 2,833 (y 1,324.34, 1,321.32, 1,318.94 ..). The game's coin stays at
  1,344 on 2,833 and is at 1,336.32 = the actor's top - 1 on 2,834, then follows it (1,333.94, 1,332.2) and is thrown up
  with it (vy 2.4 on 2,836); the model's stays at 1,343. The coin is not held by the block (+0x524 bit 12: bob_note_hold's
  condition), so it stands on the bounce actor's moving shape; the static note tile seems to be gone from 2,834 (the coin
  falls through its place onto the actor's top, 7.68 below). Not ported: the bounce actor's shape (class, size, its
  previous place for the ride) and when the tile leaves and comes back.
- **2c321a0010@6** (search candidate, 10 blocks, k = 6; runs/cand_2c321a0010_trace): first difference 2,942, Bob-omb 224
  moving right (vx 2.72, rising) into carrier 258's right side (x 160, face at 164, y 1,472 .. 1,488): the model pushes it
  out to x 171.9 (164 + 7.9); the game leaves it at 167.54, overlapping, with vx 0.6 (a throw or a side hit's speed: the
  carrier's side throw from inside the Bob-omb's query, CH_SIDE_LAUNCH, or the hit phase's). Not traced further.

## acc13, third part (2026-11-16, night): the model runs past the flip (`CH_LATE`): the fuse, the end of the switch, the P-block pocket

`w3` = `dir` + this part. New reference set **`runs/acc13L9_trace`**: 300 fresh random 9-block inputs (`mknames.py 9 300
13009`, none in the other sets; one failed in the game: 299), run with `LOCK_TRIAL_TICKS=3280` to update 5,476 with live
logs (`acc13/names_L9.txt`). Tools: `acc13/tools/late.c` (deaths with places and knock-outs of one model trial to its
end), `latecmp.py` (against a set's death log and live log up to 5,476: same Bob-ombs, same updates, places within
0.01 px, the same knock-outs; split by whether any event is after 4,952), `latecost.c`.

1. **The fuse** (main+0x10853b0, read in the machine code; `BOB_FUSE`, bob.h): called first in the move main+0x1290e30
   for every Bob-omb update; counts +0x8 down; state 1 goes to 3 in the same call; with 0 left the Die request
   main+0x128e8f0 (kind 5, cause -1). Lit by Down's enter main+0x1084420 (the breaking block's bump) with 240
   (main+0x1085c10). So a bumped Bob-omb dies on bump + 239, where its ride left it (0a92204201: 222 bumped 4,933, death
   log 5,171; 18c0026110: 222 bumped 4,934, log 5,172, after a ride of -0.65 in that update).
2. **A crushed item is there one update more** (`CH_ITEM_DEAD`, ch_find): every crushed spring and P-switch of the long
   traces is in the live log on its death update and the next; its claw sees it in state 4 and lets go with the
   cooldown (main+0x10bece0), as for a dead Bob-omb. 1540004384@1: claw 237's spring 122 crushed on 4,931; the game's
   claw takes nothing on 4,933, the model's took P-switch 152.
3. **The switch lasts 540 updates** (`CH_UNFLIP` 5470): from 5,470 the coin tiles are coins again (no static coin
   shapes, no coin-block line of sight for the claws, a blast makes loose coins again; seen: what stands on a coin block
   falls from 5,470 in every long trace).
4. **The P-blocks** (`CH_PBLOCK`; solid_static 135 = tile (2,86) and 141 = (0,87), kind 0x2b, attribute 0x810002b, object
   id 79 with flag 0x4): open while the switch is on (T->coins bit 31 from 4,931 to 5,469; solid_static_cast skips kind
   0x2b then), closed again on 5,470 when the crush test (the flip's, ch_crush_q's P-block case, which crushes "as a
   coin") runs once more for Bob-ombs, items and coins. Bob-ombs walk into (2,86) from the right and die there on
   5,470 at x 39.4 .. 40.6, y 1,375.81 (10 of the 48 late deaths of the new set).
5. **The one-way walls' side faces** (`SOLID_OW_SIDE`, solid.h): the static polylines of profile 23 (class A', att
   0x200000, +0x268 0 in heap1's heap dump, so no sensor refuses them) at x 48, rows 83 .. 88, mask 1, stop a right
   sensor. They lay inside the left wall until the pocket opens; now tested as an actor's side face that does not move
   (solid_side_ray; margin when nothing was touched at the last update). Without them a Bob-omb in the pocket walked
   out again (1b40909000 at 5,055).
6. **`CH_LATE`** (1; 0 stops at CH_END as before): a trial short of five counted at CH_END whose freed lit tiles plus 4
   per Bob-omb still in play reach `CH_LATE_NEED` (13) runs on to `CH_LATE_END` 5476 (ch_late_worth). Result word: bits
   0..15 then count the late deaths and their tiles; **bit 18** (CH_RES_LATE): the count or the tiles include an event
   after CH_END (a player must wait in the chamber before pipe B); **bit 19** (CH_RES_LATE_GU): the late part gave up,
   and the word is the one at CH_END. Bit 16 keeps its meaning (a give-up before CH_END). Trial grew by 8 bytes (late,
   dead_end, res_end) + 12 per Bob-omb (fuse) .

**Measured (`w3`).**

| Measure | Result |
|---|---|
| deaths and knock-outs to 5,476, new long 9-block set (299), every trial short of five run on (`-DCH_LATE_NEED=0`) | **293 exact (98.0%)**; of the 47 with an event after 4,952: **43 (91.5%)**; without: 250 of 252 |
| the same with the default `CH_LATE_NEED` 13 (trials that cannot reach 13 lit stop at CH_END, so their late events are missing) | 288 exact; late 37 of 46 |
| the 133 long cand traces (`runs/cand_*_trace`, LOCK_TRIAL_TICKS=3280) | 132 exact; all 8 with a late event exact (the miss is 1001351000, before the flip) |
| before this part (snap with CH_END 5476 / w1: fuse only) | cand 128 / 130 of 133; new set late 25 of 49 |
| the benchmark sets (deaths to CH_END, `CHB_CAP=4951`) | per trial identical to the installed model on all eight sets (4951 / 2995 / 1000 / 300 / 300 / 599 / 595 / 596); plain = zero-init = search build; knock-outs 598 / 597 on the new 9 / 11 sets as before; tests.sh identical |
| CH_LATE 0 | per trial identical to the installed model (new 9, 10b) |
| new 9-block set (599), default: trials that run on | **434 (72.5%)**; 98 count a late event (result bit 18); 1 late give-up |
| CPU (latecost, new 9-block set, three alternating runs each, background priority) | 148.2 s with CH_LATE 0, 165.4 s with 1: **about +12%** (pairs from -1% to +17%) |

Late deaths in the game (new long set, 45 of 299 trials have one; centre tiles): (2,86) 10 (the P-block pocket),
(19,85) 8 (against the coin block (18,84)'s right face), (5,87) 5, (4,90) 4, (5,89) 3, (11,88) 2, (22,87) 2, and one each
at (20,88), (9,95), (13,88), (6,90), (6,88), (8,88), (17,88), (21,87), (6,89), (4,88), (3,86), (21,86), (12,84), (6,87).
Within reach of (23,86): (22,87) twice and (21,86) once (3 of 48). Causes: 47 crushed (5 / 13), one fuse (5 / -1).

**Open (late part)**, by first difference: 008843a840 (3,038: Bob-omb 221 x 315.9 / 311.84, an old-window error that left
the deaths at the old end right; the model knocks out 223 on 5,374); 0338086100 (4,933: Bob-omb 225 y 1,503.54 / 1,504.1;
its fuse death on 5,172 follows); 03c2880204 (5,029: spring 229 y 1,447.5 / 1,446); 0915024009 (5,242: Bob-omb 224 rising
beside P-switch 172's box, which stands on coin block (3,88): the model treats the box as its ceiling and stops it
(x 72.1, vy 0), the game lets it rise (x 72.0, vy 2.14): the box's side and head tests from inside, main+0xe32120, not
read; same corner as 1460920308). Not modelled: what happens after 5,476 (the trial server stops there); the longest
wait that still lets Mario finish (not measured, the coordinator's); a loose coin made by a blast after 5,470 is taken
as before the flip (not seen).

## acc13, second part (2026-11-16, night): the facing +0x26c of an item from a ?-block is an input; the standard table corrected

`dir` = `ord` + this part = installed. Tools: `acc13/dirpads/run.sh <pad> ...` (boots the trial server from any pad that
hits all 38 blocks, e.g. `make_pad.py --spring-order ... --pswitch-order ...`, keeps every item and dumps springs and
P-switches at 2,197: `runs/acc13dir_<pad>_trace/3fffffffff.mem`; one boot, about two minutes), `acc13/tools/dirs.py`
(the facings in such a dump, by tile), `ordtest dir` (flips each chosen item's facing in turn).

**What the code shows (read in the binary).** The create main+0x1286ee0 sets +0x26c = 0 for every item made by a block
(kind byte 3 or 4 of the word at +0x368: main+0x12871cc..0x12871e4); the nearest player's side `!(player x > actor x)`
(main+0x1288350..0x1288368) is for other creates only. The create's three generator draws (main+0x128712c / 184 / 1ac:
+0x5f8, +0x5f4 and its sign) and the one at main+0x12873bc (another generator) do not touch +0x26c; no other generator
draw happens per hit (LOCK_RNG_OUT over the boot, `runs/acc13dir_B_trace/rng.bin`: 38 calls at each create site, the
others are Mario's). So the left-facing items turn after they are made. **What turns them is not read.**

**What the game does** (three all-38 boots, every facing at 2,197):

| pad | P-switch order | P-switches facing left | springs facing left |
|---|---|---|---|
| B = the standard route (make_pad's any-order pad with the route's order: same presses, same offsets) | 22 .. 4 | 4, 5, 8, 11, 14, 17, 20 | 22 |
| C | 21, 22, 19, 20, 17, 18, .. 5, 6, 4 | 4, 5, 7, 9, 10, 13, 15, 16, 19, 21 | 22 |
| E | 22, 20, 21, 19, 17, 18, 16, 14, 15, .. 5, 6, 4 | 4, 5, 7, 8, 10, 11, 13, 14, 16, 17, 19, 20 | 22 |

So the facing depends on how the blocks are hit (the order and the timing of the hits, not the block's data: all 38
blocks have the same flags). It is not a function of Mario's offset from the block's centre at the press (P-switch 17
at +0.05 faces left in B, right in C), and not the player's side at any fixed delay after the press (searched -3 .. 80
updates over the 54 P-switches of the three boots: at best 28 of 54). In C and E the P-switches whose left neighbour
was hit later mostly face left and those whose left neighbour was hit earlier mostly right, with exceptions, so a bump
of a neighbouring block probably turns a sitting item (not read: the bump attack main+0x138dc50 on an item in its Block
/ Out state). Every spring faces right except tile 22 (against the right wall); the P-switch of tile 4 faces left at
2,197 and is turned right by the wall on 2,199 (item_drop_init).

**Model.** `ch_item_dir` now has the game's standard table (`CH_DIR_TABLE` 1; 0 = the old one): P-switches 5, 8, 11, 14,
17, 20 (and 4, turned right again on 2,199), spring 22. `trial_init_order_dir(T, mask, k, srank, prank, sdir, pdir)`:
as trial_init_order with each chosen item's facing given (sdir[i] / pdir[i]: 0 right, 1 left, the i-th chosen spring /
P-switch in the standard order, as srank / prank; a null pointer keeps the table; the P-switch of tile 4 is always 0).
Facings given explicitly as the table's give trial_init_k exactly (ordtest dir, 600 inputs). Not checked: a spring of
tile 22 given 0, or of tile 4 given 1 (both against a wall: the game may turn them by 2,200 as it does the P-switch of 4).
For a played run in another order the facings are not predicted: measure them with `dirpads/run.sh` on a pad that
hits all 38 the same way (the facings of the hit blocks should be the same as long as the hits that matter are; not
checked), or give the standard table and take the small risk below.

**How much it matters (ordtest dir, each chosen item's facing flipped in turn):**

| set | springs: flips / result changed | P-switches: flips / changed |
|---|---|---|
| 300 random 7-block | 1,049 / 1 (300100408c spring 3) | 1,051 / 0 |
| first 300 of the new 9-block set | 1,497 / 2 (0032286404, 0802220073) | 1,203 / 0 |

## acc13, first part (2026-11-16, night): the creation order is an input (`trial_init_order`)

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc13/` (`snap` = f215e44's sim folder, `ord` = snap + this part = installed).
Tools there: `tools/ordtest.c` (`id`: trial_init_k against the identity order; `swap`: every neighbouring pair of one
row swapped, with the order-pair check; `all <mask>`: every order of one input), `tools/ordone.c` (one order).

**What the game does** (coordinator's played run `runs/order_swap_s11_12`): an item's serial is given when its block is
hit, so the hit order is the serial order within a profile. The model takes every order between two items of one
profile from their serials, and from nowhere else:

(a) **Audit: where an order between two items enters** (chamber.h, item.h, hit.h, claw.h, solid.h):
- `ch_order`'s base order (profile ascending, serial descending: newest first), then the stable y sort: the serials
  decide only between items whose keys (y at the start of the frame) are **equal**; carriers come after items.
- Through it `rank_item` (and `ChItem.prank`, `Item.upd`), which every other order reads: the update order itself (what
  a later item's query sees of an earlier one: positions, `CH_TOP_PREV`'s "before", `CH_RIDE_ORDER`, the spring scan,
  a note block's set-off by the first toucher, `CH_17AC_END`), `SolidTop.upd` / `SolidBox.upd` (cell-list order, stale
  boxes), the hit phase's list places (`hit_pair_key`: P-switch bounces `CH_BOUNCE_ORDER`, spring pairs, the carrier's
  throw `CH_THROW_PAIR` against `rank_car`), the claws' sensor order (`CH_CLAW_ORDER`: on an exact distance tie the later
  wins), the carriers' "do not throw" slots (first empty slot in touch order = update order).
- Index-order loops whose order does not matter in the model: the carrier throw list (each throw its own event), a
  spring's rider bits (each rider its own event), `onme` (membership), the note blocks' rider bits (identity).
- Serials as identities only: `on_id`, `hown`, hit box owners, `self_id`, claw `held` / `last_claw`, and
  `ch_item_of_serial` (now through `Trial.perm`).
- Bob-ombs (221..225), the claws' springs (229, 238) and coins (600 + k) are not affected.

(b) **Interface.** `trial_init_order(Trial *T, uint64_t mask, uint32_t k, const uint8_t *srank, const uint8_t *prank)`:
trial_init_k, then the chosen springs' serials (and the chosen P-switches') are handed out again by creation rank (the
item hit first gets the lowest serial of its group). `srank[i]`: the rank of the i-th chosen spring in the standard
order (left to right, tile x ascending); `prank[i]`: of the i-th chosen P-switch in the standard order (right to left).
Identity ranks = trial_init_k exactly (ordtest id: 300 / 599 / 599 / 599 of in9, new 9, 10b, new 11 byte-identical in
deaths, knock-outs and result word). Springs always before P-switches. `Trial.perm` (40 bytes) keeps
ch_item_of_serial's inverse. `ch_perm_ranks(p, n, rank)`: the ranks of permutation number p (Lehmer code, 0 = identity),
device-friendly, for a driver that enumerates orders. No host calls; works in the CUDA build (plain C).
Checked against the game: the played order of `order_swap_s11_12` (springs 7, 12, 11, 14, 20) gives the model's
standard result, as the game did.

(d) **Order pairs** (`CH_ORD_PAIRS`, `CH_ORDP` 16, `CH_ORD_NEAR` 56 px): `ch_order_note` notes every pair of tied items
(same profile, equal key, both in play, |dx| < 56: two half widths, a third actor's box between them, the steps) in every
frame, and `ch_order_claw_tie` a pair of claw candidates at exactly the same distance (any distance). `trial_order_pairs(T,
out)` returns the pairs (item indices, -1 on overflow); `ch_item_group_pos(T, j, &grp, &pos)` gives an item's place in
the rank arrays. Over-reports by design. Measured (ordtest swap; neighbouring swap = two items adjacent in one row's
order, a transposition of adjacent ranks, which flips exactly that pair's order and no other):

| set | pairs noted per trial | none | overflow | swaps changing the result | changed but not noted |
|---|---|---|---|---|---|
| 300 random 7-block (seed 13007) | mean 4.7 (1..12) | 0 | 0 | 24 of 1,502 (1.6%), 23 inputs | 0 |
| first 300 of the new 9-block set | mean 8.65 (3..16) | 0 | 1 | 36 of 2,100 (1.7%), 33 inputs | 0 |

So a trial always has some tied pairs (items falling side by side from the drop on are tied and touch), about 65% of the
neighbouring pairs; the list does not shrink the orders much, but swapping only noted pairs loses nothing so far.
Swapping a non-adjacent pair (ranks r < s) also flips each against every item ranked between them: to flip exactly one
noted pair (A, B), give B the rank just before A's (or A just after B's) when nothing between them is in a noted pair
with A or B; in general the noted pairs give constraints, and an order realises "only this pair flipped" iff the
flipped orientation of the noted pairs has no cycle.

All 2,880 orders of the 23/24 input 0086090588 give one result word, 0afff (the standard one: five counted, 12 lit).

(e) **The direction +0x26c of an item from a ?-block** (dumps of the trial server's base, `runs/acc5a_trace/0400a00011.mem`
at 2,197, all 38 items): 1 (left) for the P-switches of tile x 20, 17, 14, 11, 8, 5, 4 and the spring of 22, 0 for the
rest; all 38 blocks have the same object flags (0x06000040, child 0x06000040), so it is not the course data. On the route
Mario's x at the press (pad positions `SPRING_AT` / `PSWITCH_AT`, the base's `trace.bin`) is the block's centre + 0.05,
+ 0.55 or - 0.45 in a period of three blocks, and the P-switches facing left are exactly those pressed at + 0.05 (and
tile 4): the facing follows the player's place at the hit. Read (not checked in the
binary): the create main+0x1286ee0's start facing sets 0 for a block's item (kind byte 3 or 4) and the nearest player's
side `!(player x > actor x)` for other creates; the block handler's slot 48 (main+0x1340d70) sets it from +0x54 bits
11..15 (0 for these items: dumps). Where the 1s come from is not read (the Out state of the rise, presumably the
player's side at that moment). So it is one more player-dependent bit per block. The model's table (`ch_item_dir`: P-switches
8 and 17, spring 22) lacks P-switches 20, 14, 11, 5, 4; with the game's table the new 9-block set and 10b give
identical per-trial results (1,198 trials): a P-switch's facing has changed nothing seen so far. (Corrected in the second part, above; the reading of the rule there supersedes this paragraph's guess.)

Not done: a base state in the trial server with another creation order. The trial loop (lockhook.c LOCK_TRIALS) forks
from the all-hit boot, whose pad (search.py `Server.start`: `make_pad.build(range(4, 23), range(4, 23), ...)`) hits the
blocks in the route's order; another order needs a pad that walks back, and LOCK_TRIAL_AT moved by the detour (and the
trace's update numbers with it). No rebuild of the recomp is needed for that.

## acc12 round (2026-11-16, night): fresh 9- and 11-block sets; carrier throws on equal centres, coins and carrier sides, the coins' flip crush, a stuck query's riders, the bump's Down state; knock-outs measured

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc12/` (`snap` = 17dbd13's sim folder; `w` = 1 + 2 (coin rules), `w2` = w +
stuck + bump, `w3` = w2 less a debug print = installed). Tools there: `mknames.py` (random masks with exactly n blocks,
excluding given sets), `bench.sh <tag> <tree>` (plain / zero / hot, sequential, ends BENCH_END), `split.sh <tag>`
(coin / coin-free per set), `post.sh` (a new set's lines, coin flags, runs, knock-outs), **`ko.c` + `kocmp.py`** (the
knock-outs: a Bob-omb with +0x520 bit 10 and no death record in the .live log, up to update 4,951, as
check_candidate.py's knocked(); the model's `bob_on` 3 and its update; exact = same Bob-ombs on the same update),
`core.py` (a coin's or item's collision core from a long dump: mask words, records). Dumps: `runs/acc12d1_trace`
(0d800a08a8, profiles 75 and 70 at 0x3400, 3,345..3,360).

**New reference sets (unbiased: drawn after the rules below were written, nobody developed against them)**:
`runs/acc12s9_trace` (600 random masks with exactly 9 blocks, `mknames.py 9 600 12009`, none in in9 / in10 / in10b /
the 5,000 / 3+ sets; one failed in the game: 599; `in_n9.txt`, `coins_n9.txt`), `runs/acc12s11_trace` (600 with
exactly 11 blocks, seed 12011; one failed in the game: 599; `in_n11.txt`, `coins_n11.txt`).

1. **The carrier's throw on equal centres follows the pair order** (hit.md "acc12"; main+0x13dbc40, main+0xe28e20):
   the carrier is the earlier collider for a Bob-omb and a coin, so on equal centres it throws to the right.
   `hit_carrier_throw(..., carrier_first)`, `CH_THROW_PAIR`. Settles the coins born at a carrier's x.
2. **No carrier side stops a coin** (item.md "acc12"; main+0x1078ab0's mask words 0x200000 in every query, seen in
   all 10 dumped coins): `ITEM_COIN_SIDES` 0. Settles the 5.5 px push (0d800a08a8) and 0508804a46, 1434104901,
   3910108112.
3. **The flip kills a loose coin on a remaining coin tile** (main+0x1290e30 -> main+0xd853f0, box {8, 8, 6}, death
   main+0x128d330): `CH_COIN_FLIP`. 01e01002e2, 081a8a4900, 2115384002 (3 die, 5 live in the 10b set: all as the game).
   acc11's reading (main+0x135f740's head) was wrong: that is a player taking the coin.
4. **A stuck query joins no rider list** (solid.md "acc12"): `ITEM_STUCK_NOLINK`. 0b14006224 exact.
5. **The bump from a breaking coin block puts a Bob-omb in state 0 into Down** (bob.md "The bump from a breaking coin
   block"): `BOB_BUMP`, `bob_bump_hit`, `bob_down_exec`, Bob.down_kind / bump_face. The coordinator's 18c0026110
   (222 not knocked out) exact to 4,952.

| Set (records' ends) | snap = 17dbd13 | **w3 = installed** |
|---|---|---|
| first 5,000 | 4951 (99.0%) | 4951 (99.0%) (none worse or better) |
| 3+ deaths | 2989 (99.6%) | **2995 (99.8%)** (6 better, 0 worse) |
| 6-10 blocks | 997 (99.7%) | **1000 (100%)** (3 better) |
| 9 blocks (in9): coin / coin-free | 42/42 / 258/258 | 42/42 / 258/258 |
| 10 blocks (in10): coin / coin-free | 42/42 / 258/258 | 42/42 / 258/258 |
| 10b (599): coin / coin-free | 95/97 / 501/502 | **97/97 / 502/502** |
| **new 9 blocks (599)**: coin / coin-free | 81/83 / 514/516 | **81/83 / 514/516 (595, 99.3%)** |
| **new 11 blocks**: coin / coin-free | 103/106 / 492/493 (595, 99.3%) | **104/106 / 492/493 (596, 99.5%)** (1 better, 0 worse) |
| knock-outs (to 4,951): in9 / in10 / 10b / new 9 / new 11 | 300 / 299 / 596 / 594 / 594 | 300 / 300 / 597 / 598 / 597 |

Checks: plain = zero-init = hot per trial on every set; chamber.h passes the C++17 syntax check with the search
flags (and `-DCH_COIN_GIVEUP=1`); `tests.sh` (bob_check with the squash dumps, item_check, hit_check, coin_check,
claw_check) identical to snap's, plain = zero. sizeof(Trial) 26,200 -> 26,240 (Bob + 8 bytes).

**Open, by first differing update (w3)**: new 11: 020cc02694, 02ca040b90 (knock-outs: the model knocks out 222 at 4,932 / 221 at 4,931, the game does not), 0584e300a0 (not traced). Coordinator's 1001351000 (coin-free, 7 blocks): first difference 4,373, item 132 x 73.62 / 80.38 (a 6.8 px push), not traced further. new 9: 002a1e0201 (3,501: Bob-omb 223 on the right wall, the game launches it vy 5.51 and its death and coin come
one update earlier), 0601220849 (2,952: spring 114 y 1,453.99 / 1,464.86, coins live), 0c61080148 (4,305: Bob-omb 221
vx -0.6 / -0.1 at y 1,344: a death mismatch), 2701001a04 (3,519: item 126 y 1,519.81 / 1,519.62; the game knocks out
224 at 4,933 and 223 at 4,941). 10b: 200a8e400c (Bob-omb 221 bumped at 4,933 while in state 12: the CapBound handler's
hit (main+0x1081400 -> the state pick main+0x1298b90) not read; its path looks like Down: a ceiling bounce of -0.85),
10d0042e40 (4,244: thrown Bob-omb 222 stopped at a spring on carrier 260 in the game, x 327.79 / 332.4; the model's
knock-out at 4,942 follows), and coin paths only: 053900c202 (3,922: a coin on a bouncing note block rides it down 3.66
px), 1460920308 (4,069: a coin's right sensor inside a P-switch box that landed on it is pushed out in the model, not in
the game: the box's side test from inside, main+0xe32120, not read), 10e004a064 (one more generator draw in the game
between 4,928 and 4,944; acc11's heapat.sh found no generator at 0x72db546cf8 in a new boot's dump). Not done: 2e's
P-switch cases (04a40b0882, 10012d1085), CH_GU_CRUSHQ's tie order, task 4's classification of the old sets' remaining
49 / 5 / 0 mismatches.

## acc11 round (2026-11-16, evening): loose coins: killed in a wall at birth, the squash's draw, claws take coins; `@k`

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc11/` (`snap` = eae5640's sim folder + bob_sintab.h; `w1` = snap + 1, 2;
`w2` = w1 + 3 = installed). Tools there: `livecmp.c` + `livecmp.py` (+ `lcset.sh <tree> <trace dir> <out> names`): every
modelled actor, coins included (model coin k = the game's k-th profile-75 actor by birth), against a trial's `.live` log,
update by update, so any trial of any reference set can be compared without dumps; `coinlife.py`, `coinnear.py`
(a coin's birth and what is near it); `rngat.c` (the model's draws since the fork after given updates);
`rng/heapat.sh <name> <update> <tag>` (the game's draws since the fork, from a heap dump, deleted after); `batchk.c`
(chamber_batch with `name@k` lines). New reference set: **`runs/acc10s10b_trace`** (600 random 10-block inputs, one
failed in the game: 599; `in10b.txt`; 97 with a loose coin). `coinlife9.txt`: every coin of the 9-block set.

1. **A coin made inside a wall dies in its creation frame** (read: the enemy create main+0x1286ee0's tail, every rule checked in the machine code): the coin
   is not exempt when its vtable +0x2f0 (main+0x128d3d0 -> main+0x1290160(coin, 1, 0.0), size 1 x 1 from main+0x128f9f0)
   finds it in a wall, and then the create sends attack 13 (main+0x128f500): state 4, +0x520 0x418, +0x524 0x14 in the
   record of its creation frame, gone two frames later. The test: one segment from (x - 6, y + 8) to (x + 6, y + 8)
   (`8 * 1 - 2`; the row is max(y + 8, y + |dx tan(+0x69c)| + 0.1)) through the coin's line probe main+0x107a850
   (sides 0xD, tiles and actors' shapes); a hit counts unless it is a level top or bottom (never, for a horizontal
   segment). The probe's query has a core (query +0x88 = the coin's bg-check), so main+0xe2d920 puts each asked side to
   main+0xe20970 / main+0xe21f70 first, and main+0x1290160 marks the four side mask words with bit 23 around the probe:
   main+0xe20970 then refuses every shape of class field 0x200000 (the carriers' sides 0x8200026, read in heap1's heap
   dump; items' tops; one-way walls). So what kills is a registered P-switch box (class 0x100000; a segment starting
   inside it hits at its start, sides 15, main+0xe2e2c0) or a tile. Seen: in the 9-block set 23 coins born with
   +0x521 bit 2, every one in a P-switch box; 4 born across a carrier's left side live. `chamber.h ch_coin_inwall`
   (`CH_COIN_INWALL`); its 4 draws are made before (the Fall enter runs inside the create before the check).
2. **The up-and-down squash draws the facing** (main+0x1290e30, 0x1292688..0x1292724, instructions): after the
   sideways test (main+0xd827a0) the attack takes the facing slot +0x158 (no draw); after the up-and-down test
   (main+0xd822a0) it takes the sign of the x step x - +0x304, or, when |x - +0x304| < 0.001 (main+0x2319504), **one
   draw of the gameplay generator** (bit 0), before the death and its coins. Found from the coins' +0x5f4 (the
   create's second draw: one later than the model after such deaths in 15460080c0, 01202c2c10, 009214102a's second
   death) and confirmed with heap dumps of 15460080c0: 0 draws after 4,294, 5 after 4,295 (1 + the coin's 4), 5 after
   4,331. `CH_SQUASH_DRAW` in ch_bob_update and ch_coin_update (the coin's move is the same enemy base).
3. **A claw takes a loose coin** (`CH_COIN_CLAW`): the coin is a candidate like an item (sensor registered under the
   items' conditions, not in its creation frame; claw.md); held 22 below the hand (comp+0x20 -22, seen); comp+0x24 and
   +0x34 taken as the items' (-34, 30: the coin's component is the enemy create's crane holder; not read in the heap).
   Its state-16 object is the coin's Crane handler (vtable main+0x2931848 over the Crane Default main+0x28b39d0):
   enter = +0x121c 0 (the life stops) + the Crane Default enter
   main+0x10553d0 (Carried, item_change_state 16); update = main+0x10554b0 (item_held_exec, as for items); back to state
   0 through the coin's Basic handler: +0x121c 1 and Fall's enter (state before 16: vy 0, count kept, one direction draw).
   Seen in 3160440900: coin 326 taken at 2,970, let go 3,107, life 174 throughout. Coins are tested after the items and
   before the Bob-ombs, newest first (their sensors register in their own updates). Trial grew by 30 bytes
   (`coin_held[15]`, `coin_last[15]`).
4. **`trial_init_k(T, mask, k)`**: the trial server's `name@k` (lockhook.c steps the generator k times after the fork):
   trial_init then k draws of `T->rng`. Nothing else changes; trial_init is unchanged.

**What draws from the gameplay generator in a trial** (main+0x29a150 on `*(*(*(actor+0x48)+0x140)+0x100)+8`, the
trial server's LOCK_TRIAL_RNG 0x72db546cf8; its state at the fork is `CH_RNG0`): (a) an up-and-down squash with no x
step (a Bob-omb's or a coin's): 1; (b) each loose coin made: 3 in the enemy create (+0x5f8, +0x5f4, its sign) and 1 in
Fall's enter (+0x26c), also for a coin then killed by the in-wall check; (c) a coin's first ground update in Fall
(count 1): 1 (its sideways speed); (d) each later entry into Fall (a carrier's throw ending, a claw letting go): 1.
Nothing else (checked: 0 draws to 4,294 in 15460080c0; the 71 `@k` trials below). LOCK_RNG_OUT does not work in
trial children (their records stay in the buffer: `_exit`), so heap dumps are the way to count.

**The coordinator's `@k` set** (`runs/coordrng_trace`, 18 coin trials x k = 0, 1, 3, 7; 140c940300@3 failed in the game):
the game's deaths change with k in 4 of the 18 (0401005784@1, 1488b00041@1, 0521420341@3, 1540004384@3). The model
(`trial_init_k`) gives the game's deaths in **71 of 71** with w2 (69 with w1: the two misses were claw-takes-coin
trials; 0401005784@0/3/7 were exact by luck).

| Tree (`simwork/acc11/`) | 9 blocks: coin / coin-free | 10 blocks: coin / coin-free | 10b (599): coin / coin-free | `@k` (71) |
|---|---|---|---|---|
| snap = eae5640 | 35/42 / 258/258 | 40/42 / 258/258 | 85/97 / 501/502 (586) | - |
| w1 (1 + 2) | 41/42 / 258/258 | 42/42 / 258/258 | - | 69/71 |
| **w2 = installed** | **42/42 / 258/258** | **42/42 / 258/258** | **95/97 / 501/502 (596)** | **71/71** |

The old sets (records' ends; `bench2.sh`): first 5,000 4935 -> **4951 (99.0%)**, 3+ deaths 2884 -> **2989 (99.6%)**,
6-10 blocks 983 -> **997 (99.7%)**; `cmp.sh snap w2`: 16 / 106 / 14 / 7 / 2 better, **one worse: 2003400000** (3+ set),
traced (`runs/acc11d2_trace`, coins and claws 3,860..4,940): its first difference is a coin born at carrier 258 thrown
the wrong way at 3,867 (the open kind below); snap ended exact only because no claw took that coin (with
`CH_COIN_CLAW 0` it is exact again).

Checks: plain = zero-init = hot (`-DSOLID_HOT=1 -DSOLID_SKIP_SELF=1`) per trial on all five sets and on 10b; chamber.h
passes a C++17 syntax check with the search flags (`-DCH_COIN_GIVEUP=1` too); `tests.sh` (bob_check with the squash
dumps, item_check, hit_check, coin_check, claw_check) identical to eae5640's, plain = zero. sizeof(Trial) 26,168 -> 26,200.

Coin trajectories against the live logs (livecmp, every update of every coin, Bob-omb and item to 4,953): 9 blocks
38/42, 10 blocks 36/42, 10b 79/97 coin trials exact throughout with w2 (9 blocks 29/42 with snap).

**Open (coins), by first difference with w2:**
- **A coin born at a carrier is thrown the wrong way** (or pushed 5.5 px): 1004150253 (10b; coin 602 at 4,565, the only
  coin-trial death mismatch of this kind), 1222443088 (4,887), 242a844082 (2,857), 020a212830 (3,182), 1408c80c40 (2,872),
  2120100097 (3,561), 0d800a08a8 (3,353): the model's hit-phase throw goes left (px >= 0), the game's goes right. Probably the side launch inside the
  coin's own query (its sensors' mask words are 0, so the carriers' sides stop them: main+0x137ffa0 -> main+0x13db8f0,
  as ch_side_launch for Bob-ombs) and the push of a side sensor that starts inside a carrier's side face (solid.md
  "Wanted (mach4 c)"); not read.
- **The flip kills every loose coin** (main+0x135f740's head, +0x121d and +0xf90 bit 0 -> main+0x128ea90,
  main+0x128f0a0, main+0x13609f0; state 4 from 4,931: 01e01002e2, 081a8a4900, 2115384002); not ported: the model's
  coins live on after 4,931 (no death in the three sets depends on it so far; 01c2144804's coin landing at 4,946 is one
  draw off from there).
- 1434104901 (10b, coin 600 at 2,814: x 354 / 352.3; a death mismatch), 0508804a46 (10, coin 601 at 2,924: x 143 /
  141.337), 1460920308 (10b, coin 600 at 4,069: x 310.57 / 312.45), 3910108112 (10b, coin 600 at 4,558: x 299 / 294.10),
  053900c202 (10b, coin 600 at 3,922: y 1,343 / 1,339.34): not traced (deaths exact except 1434104901).
- Not coins: 0b14006224 (10b, the only coin-free mismatch of the 599: Bob-omb 224 at 3,251, same place (168.73,
  1399.31) and flags, vy 0 in the model, -0.1875 in the game; at 3,250 it stood on rising spring 238 with +0x658 bit 38
  (the stuck bit) and the ceiling bits, then was pushed down 4.5 px; dumped `runs/acc11d1_trace` (profiles 136, 48, 49,
  70, 28, 36 at 0x1800, 3,235..3,260; `simwork/acc11/roots/d1`); not read further);
  the post-flip bumps (0ab04008a4 223, 1201c21441 222 at 4,943; 04a40b0882 / 10012d1085 a P-switch at x 56 / 55.2).

## acc10 round (2026-11-16, afternoon): coin blocks broken after the flip, no crusher bits from the first pass, a set-off lets go

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc10/` (`snap` = 40685f6's sim folder + bob_sintab.h, `w2` = installed (`w1` the same with `CH_BRK_GIVEUP` 1, removed);
`bench2.sh`, `tests.sh`, `cmp.sh` as acc9's, writing to `acc10/ch`; `roots/a|f|g` link the dumps for chamber_check
`-root`). Dumps: `runs/acc10a_trace` (0c04100000, 0420381901, 000300d285: profiles 43, 49, 48, 136 at 0x1800,
4,925..4,953).

1. **An explosion after the flip breaks the coin blocks in its reach** (read main+0xe22210 -> main+0xe258d0 ->
   main+0xe4f830; the block actor's Break state main+0x138a7a0 / 0x138aec0, the block's touch main+0x138cec0, the bump
   attack main+0x138dc50, the frame calc main+0x8d7c70, the items' vtable +0x140 main+0x135a960). The
   earlier note ("bumps the coin blocks it does not destroy") was wrong: the nine profile-43 actors of 0c04100000 are
   the nine blocks the three explosions at the flip take (cr_blast's tiles), each a block actor in **Break** (spawn
   word 0x620121: a hit, break, from below; +0x478 = 3 from the frame it is made, +0x4bc = 2, +0x4b8 4 -> 0, the
   delete request at the fifth frame). Its collider stops nothing (P-switch 152 falls through the block at (3, 88))
   but its feet callback still runs: a feet touch at least 6 px above the block's +0x234 while the bound mode is 2
   writes the toucher's bump counter +0x2bc = 8 (unless it is running), and the toucher's next frame calc calls its
   vtable +0x140. **Springs and P-switches: vy = 3** (+0x524 bits 19, 20 and +0x658 bits 0..3, 6..8 cleared) =
   item.h; **a Bob-omb is bumped, not killed**: vy 3, knocked 1.5 away, the Down state with its fuse (0420381901
   Bob-omb 221 at 4,934/4,935: vy 2.8125, then 3.9). Not ported (attack 10 through main+0x128c510 -> main+0x128f500, the
   Down state, the fuse): the model runs the Bob-omb (or a loose coin) on without the bump, `CH_BRK_GIVEUP` 0; with 1
   it refuses the trial (`CH_GU_BUMP` = 1024): 111 of the 5,000 set, 108 of them exact without the bump, so refusing
   cost 2.2% of the trials for 3 mismatches. Not established: what the bump does to the bumped Bob-omb's death in
   4,931..4,952 beyond those three. Model: `Trial.brk` (8 bytes: 4 bits a coin, the frames its broken block still takes touches; set by
   ch_bob_die from the flip on, lowered at the block actors' place in the frame), `ch_brk_touch` (the feet's cast of
   the final vertical pass against each live broken block, solid_box_ray2_w), `ch_brk_frame`; item.h `item_step_pre`
   (t2bc 8 -> 7 and vy 3). 0c04100000 and 000300d285 exact to 4,952; 0420381901's Bob-omb 221 is bumped at 4,934 (its motion from 4,935 on is
   not modelled; its deaths are still right).
2. **No crusher bits from the first vertical pass** (solid.md "acc10"; read main+0xe19390 l. 655, main+0xe2e770,
   main+0xe270b0, main+0xe1cd80's end, main+0xe246d0): `SOLID_CRUSH_NOFIRST`, and the cast memo keeps each cast's own
   bits. 1448002270 (Bob-omb 225 at 3,518) exact.
3. **A set-off lets the block's other riders go at once** (bob.md "acc10"; main+0x138b5d0, bob_block_process):
   `BobBlocks.xrel / xlaunch` (8 bytes), chamber.h `ch_block_events` after each actor's update. 08c1248128 (Bob-omb
   224 at 4,583) exact.

4. **A Bob-omb knocked out by a blast counts** (coordinator's full runs, `runs/second388`, 08801004a1: the on-screen
   counter goes up for the lit Bob-omb of (3, 88) knocked away by the P-block Bob-omb's explosion at 5,268, which never
   reaches the death function the death log hooks). Read: the knock-out goes through the reaction main+0x123a500 ->
   main+0x123b1c0, which calls main+0x128ebd0 -> main+0x128ee30, the same defeat notice the death function
   main+0x128e8f0 calls (main+0x128ee30 itself is presentation as far as read: sounds, effects; **where the counter
   word is incremented was not found**). chamber.h: a knock-out (`bob_on` 3) now adds to `T->dead` (so `trial_result`),
   not to `die_t` (the benchmarks compare with the death log; unchanged); its explosion never happens, so it frees no
   tiles. `CH_GU_BLAST` is not set anywhere (the knock-out itself is modelled, hit.md).

| Tree (`simwork/acc10/`, records' ends) | first 5,000 | 3+ deaths | 6-10 blocks | 9 blocks | 10 blocks |
|---|---|---|---|---|---|
| snap = 40685f6 | 4931 (98.6%) | 2883 (96.1%) | 982 (98.3%) | 292 (97.3%) | 297 (99.0%) |
| **w2 = installed** (`CH_BRK_GIVEUP` 0) | **4935 (98.7%)** | **2884 (96.1%)** | **983 (98.4%)** | **293 (97.7%)** | **298 (99.3%)** |

No trial worse (`cmp.sh`: 4 / 1 / 1 / 1 / 1 better, 0 worse); plain = zero-init = hot per trial on all five sets;
chamber.h passes a C++17 syntax check with the hot flags. With `CH_BRK_GIVEUP` 1 (w1) the 5,000 set gave up 111 trials
(108 of them exact in snap) and was exact in 4,827 of the 4,889 run. **Coin-free at 9 and 10 blocks: 258/258 each**
(1448002270 and 08c1248128 were the last two); with a coin 35/42 and 40/42 (unchanged).
`tests.sh` (bob_check with the squash dumps, item_check, hit_check, coin_check, claw_check): identical to 40685f6's
(acc9 `t_w1_plain.txt`), plain = zero-init. The knock-out count (item 4) changes no benchmark line (they compare `die_t`);
the installed tree gives the same lines as w2 on the 9- and 10-block sets, plain = hot.

## acc9 round (2026-11-16, midday): the reference set at 9 and 10 blocks; +0x17ac's moment, the head-owner test, which shape update rides, a top's "before"

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc9/` (`snap` = e265112's sim folder + bob_sintab.h, `w1` = installed;
`bench2.sh` now also runs `in9.txt` / `in10.txt`, `cmp.sh`, `tests.sh`, `classify.sh`, `coins.py <trace dir> names`
(first live profile-75 actor), `core.py <mem> <serial> from to` (an item's chosen feet / head records and their shapes'
owners from a 0x5800 dump)). Reference sets: **9 blocks** `runs/acc8s9_trace` (acc8's 300 names), **10 blocks**
`runs/acc9s10_trace` (300 names, `LOCK_TRIAL_TICKS=2757`, records to 4,953); `in9.txt`, `in10.txt` (tolines.py).
Dumps: `runs/acc9d9_trace` (the 9-block mismatches, 0x1800), `runs/acc9e_trace` (0420381901, 000300d285, 0428780901,
profiles 48/49 at 0x5800, 3,890..3,926).

1. **+0x17ac is taken at the end of the spring's own update** (item.md; main+0x13b8430 l. 570-610): the hit phase read
   +0x658 at the frame's end, after a later actor had changed it. `ChItem.a17ac`, `CH_17AC_END`. 0200281907, 0428780901.
2. **The stack bump's head-owner test** (item.md; main+0x12941e0 l. 333-378): no bump when what the bumper's head hit
   stands on the bumper. `ch_head_owner_on_me`, `Item.hown` (Item grew by 8 bytes: chamber_init.h's item blobs too,
   `CH_INIT_ITEM_SIZE` 336), `CH_BUMP_HEADOWN`. With 3: 0420381901 exact to 4,935.
3. **`SOLID_HDEC_RESOLVE` on** (solid.md; main+0xe1de50 l. 261, read before, now with the callers' `hdec`):
   0420381901 162 at 3,895, 0106d21008 item 132 at 4,084.
4. **A top's "before" while its owner has not updated, and which shape update rides a rider** (solid.md "Riding";
   seen in a 0x5800 dump): `CH_TOP_PREV`, `CH_RIDE_ORDER`, `ChItem.psx/psy/pspress/upd_done/prank`. The "x 56 column"
   kind (two items overlapping, the lower one updating first): 000300d285 (to 4,935), 3008a64002, 0284160406 exact.

| Tree (`simwork/acc9/`, records' ends) | first 5,000 | 3+ deaths | 6-10 blocks | 9 blocks | 10 blocks |
|---|---|---|---|---|---|
| snap = e265112 | 4931 (98.6%) | 2882 (96.1%) | 980 (98.1%) | 287 (95.7%) | 287 (95.7%) |
| **w1 = installed** | **4931 (98.6%)** | **2883 (96.1%)** | **982 (98.3%)** | **292 (97.3%)** | **297 (99.0%)** |

No trial worse (`cmp.sh`: 0 / 1 / 2 / 5 / 10 better, 0 worse); plain = zero-init = hot per trial on all five sets;
`tests.sh` identical to snap's (plain = zero); chamber.h passes a C++17 syntax check with the hot flags.
**At 9 and 10 blocks, by whether the game's trial has a loose coin** (the batch's flag; a profile-75 actor in the live
log gives the same 42 trials in each set): 9 blocks 257/258 coin-free (99.6%), 35/42 with a coin; 10 blocks 257/258
(99.6%), 40/42. The coin-free mismatches left: **1448002270** (9; Bob-omb 225 at 3,518 under rising P-switch 166's box,
pushed to x 376.1 against the right wall: the model's up/down squash fires (feet on the floor, bit 22's slot 5, feet
crush bit from 166's box), the game's does not; Bob-omb core dump `runs/acc9g_trace` made, not yet read) and
**08c1248128** (10; dumped to `runs/acc9f_trace`, not yet classified). The coin trials' first differences are mostly
note-block launches (vy 5.7) where a coin touched the blocks.

## acc8 round (2026-11-16, late morning): the held P-switch's box, the touch rule's centres, the throw inside the query, the note block on a tile edge

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc8/` (`snap` = 5996a1f's sim folder + bob_sintab.h; `w1`..`w4` cumulative;
`bench2.sh` (now one process at a time), `tests.sh` (with acc6's squash root `b/sqroot`), `cmp.sh`, `w.py` (words of an
actor per update from a .mem), `recs.py` / `core.py` (solid2's)). The acc7 table's guesses for the first two open kinds
were wrong; what the code says:

1. **w1: a held P-switch has its box only if box on worked at the take** (item.md "A claw's take", read main+0x136e5e0 =
   the state-16 object's ENTER, main+0x136e6a0 its exit, 0x13e91f0, 0x13d7240). `CH_HELD_BOX` (a fit) is 0 and item.h's
   state-16 exit no longer calls box on. 000c220001 (225 at 3,879: the "one-way column" case; it was P-switch 178's box,
   thrown out of the claw by a carrier, that the model's Bob-omb met) exact to 4,931.
2. **w1: the touch rule compares positions plus offsets, not box middles** (hit.md, read main+0x1202678..0x1202728;
   `HitBox.cx/cy`). 0800000000 (222 at 3,863: the other "one-way column" case) exact.
3. **w2: a carrier side's throw happens inside the query** (bob.md "A carrier side's throw inside the query"; bob.h
   `bob_collide_q` / `bob_collide_post`, chamber.h throws between them). 04620a4230, 02282100c0 (the "vy 2.4 / 0" kind),
   0008910860, 1ca0400220 (the "state-12 x 0.5 px off" kind), 0001800420 exact.
4. **w3: the note blocks a landing touches** (solid.md "Which note blocks a landing touches", read main+0xe2e770's tail,
   main+0xe26fa0, main+0xe24630): every note box the final feet cast hits, inclusive widened test; 2040860110 exact.
5. **w4: a claw-held P-switch bounces off an enemy too** (hit.md; `!carried` in chamber.h's bounce pairs was not from
   the code). 0041121a81 (P-switch 180 at 3,120), 00108c0001 exact.

| Tree (`simwork/acc8/`, records' ends) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap = 5996a1f | 4916 (98.3%) | 2874 (95.8%) | 971 (97.2%) |
| w2 = snap + 1..3 | 4926 (98.5%) | 2879 (96.0%) | 977 (97.8%) |
| **w4 = w2 + 4, 5 (installed)** | **4931 (98.6%)** | **2882 (96.1%)** | **980 (98.1%)** |

No trial worse (cmp.sh: w4 against snap 15 / 8 / 9 better, 0 worse). w2: plain = zero-init = hot on all three sets,
tests.sh identical to snap's. w4 the same: plain = zero-init = hot (`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1`) per trial on
all three sets, tests.sh identical to snap's (plain = zero), chamber.h passes a C++17 syntax check with the hot flags.

**Open after acc8.** Of the 6-10 set's 22 mismatches with w2 only 6 had no loose coin by the batch's flag (2040860110
now exact; 000300d285, 0420381901, 1342808508, 1400b34800 (the last two not dumped)); the rest are coins, and the flag
misses some (05070200c6 223 at 3,685: a loose coin is on spring 142 in the model's rider search at 3,684). Singles:
0420381901 (P-switch 162 on rising spring 181 under the one-way ceiling at 3,895: game y 1548 = the ceiling less 20,
model 1548.36 on 181's top, then 162's stack bump zeroes 181's vy; the head/feet choice of main+0xe1de50 or the
P-switch's head sensor: not settled); 000300d285 (item 170 at 3,922 put 10 px up onto rising spring 238's top from
below: not looked into; the item core is beyond the 0x1800 dump); 0428780901 (spring 108 riding P-switch 176, a step
short by 0.2, 0.04 ... px decaying by 0.2 an update from 3,921: a spring push the model does not make); 0c04100000
(after the flip: Bob-omb 223's explosion bumps the coin blocks, profile-43 actors appear at (56, 1408), (88, 1408), (88,
1440), and the bumped block at (3, 88) launches P-switch 152 with vy 3 at 4,934: block bumps by a blast are not
modelled).

## acc7 round (2026-11-16, morning): the tie's owner, the Bob-omb pair order, the parachute on a note block

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc7/` (`snap` = 74a0de3's sim folder + bob_sintab.h; `w1` = snap + 1
and 2 below; `w2` = w1 + 3 = installed; `bench2.sh`, `tests.sh`, `cmp.sh`, `classify.sh` as acc6's; `coinflag.c` (the
batch's coin flag per input), `pick.py` / `pickc.py` (mismatching inputs without / with a loose coin), `b30.py <mem> t0
t1` (the updates where a Bob-omb has +0x528 bit 30), `regress.sh`). Dumps: `runs/acc7a_trace` (27 inputs, profiles 48,
49, 136, 70, 28, 75 at 0x1800), `runs/acc7b_trace` (seven note-block inputs with the bounce actors, 36 included, 0x2000).

1. **A tie between feet records: the owner of last update's record, not its shape** (solid.md "Ties"; read
   main+0xe212b0 in the instructions: 0xe21458..0xe2146c load last update's chosen record's shape (core+0xa30 +
   dir * 0x188 + slot * 0x38) and compare it with the new shape, then **that old shape's +0x278 (owner)** with the new
   shape's owner). When a P-switch lands, its top is replaced by its box in the lists (chamber.h `ch_item_shapes`), so the
   model's lookup of the shape ridden last (by on_id among the tops) found nothing and gave last_owner 0; the game still
   compares the owners. `SolidSensors.last_owner` (the owner of the last chosen feet record, from on_id) now stands in
   when that shape is not listed. 2022010001 (P-switch 162 on 146 at 3,152: 146's box against carrier 258's top, both at
   1,360) and 0000510081 (spring 140 at 3,217) exact.
2. **Bob-omb against Bob-omb in the game's pair order** (hit.md "The order of the pairs"; main+0x11ff860 read again in
   the instructions: the gate at 0x1201f08 is the callback's own +0x528 bit 27 (+0x52b bit 3) at the time of the call;
   the same-place block 0x12026f4..0x12027ec: timer = me's state object (x21 = actor+0x6b0) +0x2a8, bits 27 and 30 on
   me unless me or the other has bit 30, **the timer set to 8 whenever the places, the timer, the speeds and the
   facings pass**). The model ran each Bob-omb's callbacks in turn (221 first, partners newest first); the game calls
   0xe28af0(s, p) in hit_pair_key order (Bob-ombs at list places 225 .. 221, so the lower serial is the later collider
   s), s's callback then p's. With three Bob-ombs at one place and a fourth touching them, which of them got the timer
   (and so the 8-update rhythm of the bits) followed from that order (0420b20901: 224's push touch sets 223's bit 27
   first, so 223 is gated and gets no timer at 2,556; 223 alone at 2,563, 221 and 222 at 2,564, ...; `b30.py`).
   0420b20901, 24203a0901, 04207a0801 exact (and in the new sample 0880300001, 0400780901, 1499000001, 0422120900,
   1099400001, 2041031080, 0488008900, 0010300400; 0000006040, the old witness, still exact).
3. **The parachute ends on the update after a note block launches it** (bob.md "State 2"; read main+0x10581a0 = the
   state 2 object's vtable +0x38, the post-collision hook, and main+0x1290900, the note-block launch, which sets +0xcfc
   bit 24; main+0x128b250(actor, 2) clears it after the update). The hook sets s2+0x8c bit 2 when +0xcfc bit 24 is set
   and neither "+0x658 bit 3 clear and +0x660 bit 3 set" nor the same for bit 2 holds; main+0x1058d00 then ends the
   descent at the next update. The inventory had "+0xcff bit 0 never set". bob.h `Bob.fcfc`, `bob_state_hook` (called after
   the query in `bob_step_solid` and `ch_bob_update`). The commonest kind of the 3+ sample: 0210408001, 0011004400,
   000040c001, 0080409001, 0410210000, 0000449001 (Bob-omb 221 lands on tile 12's block in its descent at 2,831 and is
   launched at once by a set-off) exact.

| Tree (`simwork/acc7/`, records' ends, deaths to 4,946 compared) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap = 74a0de3 | 4912 (98.2%) | 2859 (95.3%) | 953 (95.4%), 1 given up |
| w1 = snap + 1, 2 | 4912 (98.2%) | 2866 (95.5%) | 970 (97.1%), 1 given up |
| **w2 = w1 + 3 (installed)** | **4916 (98.3%)** | **2874 (95.8%)** | **971 (97.2%)**, 1 given up |

No trial worse (`cmp.sh`: w2 against snap 4 / 15 / 18 better, 0 worse); plain = zero-init = hot
(`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1`) per trial on all three sets for w1 and w2.
`tests.sh` (bob_check with the squash dumps, item_check, hit_check, coin_check, claw_check): w2 identical to snap, plain =
zero-init. Headers pass a C++17 syntax check with `-DSOLID_HOT=1 -DSOLID_SKIP_SELF=1` (chsearch.cu itself not compiled).
`regress.sh` (chamber_check's first difference on all 792 dumped inputs in `runs/*_trace`, snap against w2): 24 later
(23 now exact to the dump's end), none earlier. Among them three of the old table's "item x off" kind:
**0029380905** (item 108 @3,311), **0520780901** (P-switch 162 @3,090) and **04c3500000** now exact; **0428780901** moves
from 2,895 to 3,921 (item 108, x 107.179, y 1,552: not looked at). Still at 3,327: 05070200c6 item 120 (x 306.08 / 300.58).

**The classification (2026-11-16, acc7; 15 + 15 mismatching inputs without a loose coin by the batch's flag, drawn
with snap; first difference with w2; 6 more from the 3+ set with a loose coin).** Of the 3+ set's 141 mismatches with
snap only 20 had no loose coin (6-10: 27 of 46): **in the 3+ set the coins are now the bulk (121 of 141)**.

| Kind | 3+ | 6-10 | Inputs (actor at update) | State |
|---|---|---|---|---|
| parachute launched by a note block | 6 | | 0210408001, 0011004400, 000040c001, 0080409001, 0410210000, 0000449001 (221 @2,832) | **w2, exact** |
| Bob-omb pair order (same-place timer) | | 8 | 0420b20901, 04207a0801, 0400780901, 1499000001, 0422120900, 1099400001, 2041031080, 0488008900 | **w1, exact** |
| top tie, owner of the record | 2 | | 2022010001, 0000510081 | **w1, exact** |
| (exact with w1 / w2, the kind not looked at) | 2 | | 0010300400, 0880300001 | exact |
| a Bob-omb moving right into the x = 4 column of one-way pieces (game: no wall one update longer) | 2 | | 000c220001 225 @3,879, 0800000000 222 @3,863 | open (solid: the one-way wall's side test) |
| a carrier's throw onto a spring: vy 2.4 in the model, 0 in the game | | 2 | 04620a4230 221 @4,084, 02282100c0 225 @4,662 (both at x 355.9, on a spring, state 12) | open (the carrier's reaction / throw order) |
| note-block landing on a tile edge (feet's left end exactly on 192: the game makes tile 11's actor too) | | 1 | 2040860110 124 @2,957 | open (which blocks a feet record touches: the shape's owner callback, not read) |
| state-12 Bob-omb x off by 0.5 to 0.8 | | 2 | 0008910860 221 @2,809, 1ca0400220 221 @2,753 | open |
| others, one each | 3 | 2 | 00108c0001 238 @3,403 (y 1.4, state 12), 0c04100000 152 @4,934 (after the flip, x 56), 0001800420 225 @3,412 (x 0.03); 0420381901 181 @3,895 (vy 0 / 5.3125 leaving spring 130), 000300d285 170 @3,922 (y 10 at x 56) | open |
| coins (with the flag) | 6 | | 0600080081, 3001000011, 0004100800 (a note block at x 56 / 152: a loose coin's touches, as below), 104000000c (claw 228), 0801080201, 0600040001 | open (coins) |

1200000400 (counted without a coin by the flag) is a coin case: its coin 404 falls at x 120 in the game; the model's
coin (its serial 600) lands on the note blocks of tiles 3 and 4 at 3,459 and its bounce actors launch Bob-omb 221 at
3,489. The batch's flag only sees coins taken by a blast before the flip; so it undercounts loose coins.

**Open after acc7, in the order of the counts:** coins (most of the 3+ set's mismatches; see the kinds in the acc6
hand-over: a coin's landing and note-block touches, a claw taking a coin, the wedged coin of 0468000001); the one-way
column at x = 4 against a Bob-omb moving right (000c220001 225 @3,879, 0800000000 222 @3,863: the model turns it one
update early); a carrier's throw onto a spring (04620a4230 221 @4,084, 02282100c0 225 @4,662: model vy 2.4, game 0);
state-12 Bob-ombs 0.5 px off (0008910860, 1ca0400220); which note blocks a landing touches (2040860110: the feet's left
end exactly on a tile edge, the game sets off both tiles: the static box shapes' owner callback, main+0x138ceb0, reached
from the query: not read); the crush query's cell-list order (0660240121, `CH_GU_CRUSHQ`); after the flip, hit.h's blast
segments without the coin blocks and a death by a later blast (`CH_GU_BLAST`); the owners' stuck bit.

## acc6 round (2026-11-16, early morning): the crush query settled; late deaths count

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc6/` (`snap` = b4f5414's sim folder + bob_sintab.h; `w1` the working
copy; `inst` the installed tree; `bench.sh`, `hot.sh`, `tests.sh`, `cmp.sh` as acc5's; `bench_e.sh` and `in*_e.txt`:
the benchmarks with the game record's end, below). Dumps: `runs/acc6a_trace` (0660240121, 4,926..4,933).

1. **The crush segment: `CH_CRUSH_SEG` 2, on** (crush.md "The query"; read main+0xd853f0, 0xd85830, 0x1077c40,
   0x107a850, 0x107aa80, 0xe2d2e0, 0xe2d600, 0xe2d920, 0xe2d150, 0xe2e2c0, 0xe312c0). The query is over tiles and
   actors' shapes, the nearest record decides, only the grid cells floor((min - 0.001) / 16) .. floor(max / 16) are
   visited. For the coins this is exactly acc5's closed intervals (w5), which is why both give the same trials; the
   cells are what spare 0000e80101's Bob-omb 225 (B.x 287.998 never visits coin (18, 86)'s column), and A inside a box
   on its edge is a hit (main+0xe312c0's output byte only sends the test to the faces first). `ch_crush_seg2` adds the
   other shapes: on the 3+ set another shape was hit 27 times, never nearer than the coin; one tie (an A-inside record
   of a coin and of P-switch 162's box at distance 0, 0660240121 spring 108 at 4,931, in a model state that has
   already left the game's) is given up (`CH_GU_CRUSHQ`): which wins is the order of the cell's list, not read.
2. **0204000008 is not a counter-example.** The game crushes Bob-omb 221 there (`runs/acc5c_trace`: state 4, +0x524
   0x11 at 4,931; `batch/acc5c.trials.jsonl` has the death at 4,930). The benchmark line came from enum5's record of
   that input, which stopped at 2,586 (the trial loop's early stop). **358 lines of the first-5,000 set and 36 of the
   3+ set are such stopped records**, and the benchmark compared the model's later deaths with nothing.
   `chamber_batch.c` now reads an optional `E <end>` after a line's deaths and leaves out both sides' deaths after it;
   `simwork/acc6/in5000_e.txt`, `in3d_e.txt` carry it (the 6-10 set has none). `CHB_CAP=<update>` caps every line.
3. **Deaths after 4,931 count, and free lit tiles.** Full game runs (`batch.py acc6late`, `batch/acc6late.jsonl`):
   0042100201 has a parachute Bob-omb crushed on 4,941 at (22.5, 86.6) tiles; the second visit loads the lit Bob-omb of
   (23, 86), which none of the deaths on or before 4,930 reaches, and the counter (16) includes the late death.
   0430780901's death on 4,937 is counted too (count 10). So a trial with four crushes at the flip and a fifth Bob-omb
   crushed a few updates later can win; the model, which stops at 4,931, cannot see it. The window: the second visit's
   lit Bob-ombs load after 5,100 (`analyze.py`), so a death up to then can free a tile (not checked where between 4,946
   and 5,100 the chamber stops mattering). The trial loop's records end at 4,946, and only 24 of 117,000 trials had
   a death in 4,931..4,946 (README), so this is rare, but it is part of the lock. **Not done: running the model on.**
   These later deaths are not the flip's crush (main+0xd853f0 only fires on the update the world state changes); they
   are the squash path with the coin blocks as solid tiles, so the model needs the blocks in solid.h's static casts
   from 4,931 on (today they are SolidBox stand-ins on 4,931 only) and its squash test each update.

| Tree (`simwork/acc6/`) | first 5,000 | 3+ deaths | 6-10 blocks | with the records' ends: 5,000 / 3+ |
|---|---|---|---|---|
| snap = b4f5414 (`CH_CRUSH_SEG` 0) | 4773 (95.5%) | 2835 (94.5%) | 948 (94.8%) | 4907 (98.1%) / 2837 (94.6%) |
| w1 = installed (`CH_CRUSH_SEG` 2) | 4777 (95.5%) | 2852 (95.1%) | 949 (95.0%), 1 given up | 4912 (98.2%) / 2854 (95.1%) |

Against snap: 23 better, 1 worse on the old inputs (0204000008, the stopped record); with the ends, 22 better on the
5,000 and 3+ sets (and the 6-10 set's one) and none worse. Plain = zero-init on the 3+ and 6-10 sets. The installed
tree's hot build (`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1`) is per-trial identical on all three sets; `tests.sh` (bob_check
with the squash dumps, item_check, hit_check, coin_check, claw_check) identical to snap's, plain = zero; chsearch.cu
passes a C++ syntax check with the new code. **For the search:** a rebuild picks up `CH_CRUSH_SEG` 2 and the new
give-up bit 512 (`CH_GU_CRUSHQ`); and a near-miss whose fifth Bob-omb dies after 4,931 is a possible win the model
cannot see (item 3).

### acc6, second part: the model runs past the flip (`CH_END` 4,946)

**The window [read: README "The route", full runs `batch/acc6late.jsonl` with their `live.bin`].** Mario leaves the
chamber through pipe B; while he is in the pipe every actor of the area stands still (0042100201's full run, RIGHT
from 4,940 as `batch.py` does: the chamber's actors move up to the live log's update 4,951 and not after; the area is
gone at about 5,005). A parachute Bob-omb still alive then is lost (the second visit does not reload its row). So on
the standard route **a death counts up to 4,951**, and its explosion frees tiles for the lit Bob-ombs that load after
5,100. Mario can stand in the chamber longer before taking pipe B; how long the route then still allows (the
P-switch's 540 updates, paused in pipes, against pipe C at about 5,785) is **not established**: the window's end is in
part the player's choice. The trial server runs every trial to 4,946 and records deaths to there; nothing in this
round needed a longer trial, so `LOCK_TRIAL_*` was not looked at. What kills after the flip: in the five dumps below
always the squash path (coin blocks pressing a Bob-omb that a carrier or spring moves into them; `bob.h`'s squash, now
fed the blocks); main+0xd853f0's crush fires only on the flip's update. A Bob-omb knocked out by a later explosion's
blast: not seen; the model still gives up on another Bob-omb in a blast's reach (`CH_GU_BLAST`).

**The last updates (acc6, third part).** The live log numbers updates one lower than the dumps and the model (Bob-omb
223 of 0042100201: dead at the live log's 4,941, the dump's 4,942), so the last update on which the chamber moves on the
standard route is the model's **4,952**; `CH_END` is now 4,952 (was 4,946). The trial server's length is a setting:
`LOCK_TRIAL_TICKS` (default 2,750, lockhook.c), passed with `oracle.py --env LOCK_TRIAL_TICKS=2760`
(`runs/acc6c_trace`: 0002050801, 0430780901, 244083a000, 0042100201 and three 3+ trials with four deaths, 0020000004,
2000020000, 000200000a, dumped 4,940..4,956): every actor exact on every update to 4,956 with `-DCH_END=4956`; no death
in 4,947..4,956 in those seven, and a model run to 4,956 of the 3+ and 6-10 sets has none either. Out of play from the
pipe on: in the full run every chamber actor (carriers included) keeps the same place from the live log's 4,952 to
5,004, so nothing in motion can still kill, and then the area is left (the second visit reloads the room without the
parachute Bob-ombs). The benchmarks' game records still end at 4,946 (a new trial batch with LOCK_TRIAL_TICKS >= 2,756
would cover the rest).

**The model** (`CH_FLIP` 4,931 for the flip's own rules, `CH_END` = `CH_LAST` the last update run (4,946, then 4,952: below),
`CH_UPDATES` follows): `solid_static.h` now carries the 15 coin tiles from the heap dump's grid (appended after the
644 old shapes, so their numbers and chamber_init.h's `gstat1` are unchanged; in the cells in the game's list order;
attribute 0x08100008, the word they answer while the P-switch is on), and `solid_static_cast` tests a coin shape only
while `SolidTiles.blk` (set by ch_frame to `&T->coins` from the flip on, read at each cast so a coin taken by an
explosion earlier in the frame is gone) has its bit. So every feet, head and side cast sees the blocks from 4,931 on
(`CH_SWITCH_BLOCKS` 0: the SolidBox stand-ins of 4,931 are off), the squash test sees them every update, items crushed
at the flip stay out, explosions free tiles as before (no loose coins after the flip: none in the dumps), the claw's
take sees them (`ch_coin_los` from the flip on). The linear segment queries (`solid_tiles_seg`, `solid_los_blocked`)
skip the coin shapes: hit.h's blast segment tests do not see the blocks after the flip (not needed by any case here;
listed as open). The P-blocks at (0,87), (2,86), (0,82) that change with the switch lie in or behind the left wall and
are not modelled. chamber_check compares to `CH_LAST`.

**Checked update by update** (`runs/acc6b_trace`, 4,920..4,946, profiles 136, 48, 49, 70, 28, 36, 75 at 0x1800):
0002050801, 0002050021 (death 4,945), 0430780901 (4,937), 244083a000 (4,944), 0042100201 (4,941): every Bob-omb,
item, claw and carrier exact on every update to 4,946, and the five trials exact in chamber_batch (all five were wrong
before). Cost for the search: 15 more updates of 2,749 (0.5%) and a test per coin shape in the casts.

| Tree (`simwork/acc6/`, records' ends, deaths to 4,946 compared) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| installed acc6 part 1 (`CH_END` 4,931) | 4912 (98.2%) | 2854 (95.1%) | 949 (95.0%), 1 given up |
| w2 = installed (`CH_END` 4,946) | 4912 (98.2%) | 2859 (95.3%) | 953 (95.4%), 1 given up |

Late deaths (after 4,930 in the log) in the game's records: none in the first-5,000 set, 4 in the 3+ set (0002050021,
0002050801, 0042100201, 0081000046), 3 in the 6-10 set (0430780901, 2c40810000, 244083a000): **the model gets all 7**
(those trials exact). Also exact now: 0820008401 and 04e0420320 (the static blocks at 4,931 in place of the
stand-ins). No trial worse. Plain = zero-init and the hot build (`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1`) per-trial identical
on all three sets; `tests.sh` identical to the part-1 tree, plain = zero; chsearch.cu passes a C++ syntax check.

### acc6 hand-over (context spent)

Not started, in the coordinator's order: the top tie at equal height (2022010001 P-switch 162 at 3,152; 0000510081
spring 140 at 3,217; solid.md "Ties"); three Bob-ombs at one place and the same-place touch (0420b20901, 24203a0901,
04207a0801, Bob-omb 221 at 2,637; hit.h `hit_bob_same_place` and the pair order); note-block launch or landing
(1200000400, 2040860110, 1a54104040, 0004300400); items 1.5 px or more off in x (0428780901, 0029380905, 05070200c6,
0520780901); the crush query's cell-list order for the one tie (0660240121: the order of a cell's list between a
course tile and an actor's box; the registration of actors' shapes in the grid is the thing to read); coins. Open from
this round: hit.h's blast segment tests do not see the coin blocks after the flip; how long Mario may wait before
pipe B; whether a death by a later explosion's blast counts. Tools: `simwork/acc6/bench2.sh <tag> <tree>` (plain,
zero-init and hot on the three sets with the records' ends), `tests.sh`, `in*_e.txt`.

## acc5 round (2026-11-16, night): half ride, push clamp, the take at the flip, the crush segment

Scratch `extracted/levels/3V8-C74-BMF/simwork/acc5/` (`snap` = a73333d's sim folder + bob_sintab.h; `w1`..`w5`
cumulative; `bench.sh`, `tests.sh`, `hot.sh`, `cmp.sh` as solid4's; `classify.sh` (chamber_check's first difference per
input, roots in `roots/`); `pick2.py` (mismatching inputs not dumped before, split by the batch's coin flag:
`chamber_batch_coin.c` prints `coin0/1`); `ridechk2.py`, `ride3.py` (rides against a top's step), `shape.py` (a shape's
ride inputs from a dump)). Dumps: `runs/acc5a_trace` (20 of the 3+ set), `acc5b_trace` (20 of the 6-10 set), both
48, 49, 136, 70, 28, 75 at 0x1800; `acc5c_trace` (0204000008, 0000e80101, 4,926..4,933, 0x5800).

1. **w1, the spring's own preExecute halves a rising ride** (item.md "A held item set down on a rising spring"; read
   main+0x13b83f0). Kind "the half ride" of the mach4 table: 0400510901, 0000400251, 0000023101, 0200050010,
   0080110003, 0012800021, 2210118c40 exact to 4,930.
2. **w2, the spring push is clamped to [-4, 4]** (item.md "The spring's own mechanism" step 1; main+0x13b848c `fmin`,
   the pseudo-C showed only -4), and `item_carry_after` gets bob.h's [-4, 4] (main+0x1294444). 0012328046 exact;
   0020083000 moves from 2,813 to 3,406 (a coin), 0028012001 from 3,148 to 4,106 (claw 228).
3. **w3, the take re-runs the line of sight, and on 4,931 the coins are solid** (read main+0x13e87c0: with the version
   level >= 1 it calls the component's vtable +0 = main+0x10be860 again before taking, i.e. the whole "can it be taken"
   with the segment test main+0xd84ff0 -> main+0xe2d2e0; chamber.md "The switch frame" (b): from the flip every coin
   tile answers kind 8). The actors are where the hit phase saw them, so only the coins are new: chamber.h
   `ch_coin_los` / `CH_SWITCH_TAKE_LOS`. The commonest non-coin kind of the fresh 3+ sample: a claw's candidate of the
   end of 4,930 taken at 4,931 in the model, refused in the game (claw 237's +0x5f8 = 222 at 4,930, 0 at 4,931 in
   082000000a), so the model's Bob-omb was held when the crush came. 082000000a, 2100800000, 0028000408, 0000002885,
   2003200000, 0000080148, 0400a00011 exact.
4. **w4 / w5, the crush segment (partly settled; NOT installed)**. Read: main+0x1290e30 0x129208c..0x12920d0 passes
   +0x254 to main+0xd853f0; main+0xd85830 rebuilds the segment (2 + (x - hw), (x + hw) - 2) round its middle by its
   length and the ground's angle; with +0x254 < 0 and the version level (*(main+0x2a692f8)+0x28, **5** in
   `runs/heap1_trace/heap_2400.bin`) > 3 both ends move by -(+0x254); the query is main+0x1077c40 -> main+0x107a850 with
   face mask 1. Four of the fresh 3+ sample (0000900003, 0001018081, 0480140001, 0000380009: a Bob-omb at x 101.9, so
   A.x = 96.0 exactly, the right edge of coin (5, 96)) are crushed in the game and not by cr_hit's tile floors.
   `ch_crush_seg` (w4: A inside a coin tile with inclusive bounds, or the left face within 1e-5 squared) gains 22
   trials and loses two: 0000e80101 (Bob-omb 225's B.x = 287.998, 0.002 short of coin (18, 86)'s left face: the game
   spares it, so no such tolerance; w5 takes closed intervals and keeps it exact) and **0204000008** (Bob-omb 221 at
   (69.9, 1406.999), rising: A.x = 64.0 = the right edge of coin (3, 88), first height 1,409.999 inside it; the game
   spares it, `runs/acc5c_trace`), while 0008900040, 010c001000, 0c02004001 (the same x 69.9 and coin, y 1,404.1 to
   1,404.8, so only the second height y + 8 is inside the coin) are crushed in the game. Not found why; the nearest-hit
   choice of main+0x107a850 (another shape met at the same distance) is the first thing to read. `CH_CRUSH_SEG`
   (default 0 in the working tree).

| Tree (`simwork/acc5/`) | first 5,000 | 3+ deaths | 6-10 blocks | no loose coin: 5,000 / 3+ / 6-10 |
|---|---|---|---|---|
| snap = a73333d | 4730 (94.6%) | 2781 (92.7%) | 934 (93.4%) | 94.8 / 96.2 / 94.8 |
| w1 | 4749 (95.0%) | 2801 (93.4%) | 940 (94.0%) | 95.2 / 97.1 / 95.5 |
| w2 | 4749 (95.0%) | 2805 (93.5%) | 944 (94.4%) | 95.2 / 97.2 / 96.0 |
| **w3 (installed)** | **4773 (95.5%)** | **2835 (94.5%)** | **948 (94.8%)** | 95.7 / 98.2 / 96.4 |
| w4 (not installed) | 4777 (95.5%) | 2852 (95.1%) | 948 (94.8%) | 95.8 / 98.9 / 96.3 |
| w5 = w4 with closed intervals (`-DCH_CRUSH_SEG=1` on the installed tree) | 4777 (95.5%) | 2852 (95.1%) | 949 (94.9%) | 95.8 / 98.9 / 96.4 |

None worse than the row before through w3 (`cmp.sh`); w4 against w3: 0204000008 and 0000e80101 worse (above); w5
against w3: 23 better, 0204000008 worse. The installed tree is w6 = w5 with `CH_CRUSH_SEG` 0: its hot build
(`-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1`) is per-trial identical to w3's plain lines, and with `-DCH_CRUSH_SEG=1` to w5's;
its checkers are identical to snap's, plain = zero. Plain =
zero-init on the 3+ and 6-10 sets in every row; `tests.sh` (bob_check incl. the squash dumps, item_check, hit_check,
coin_check, claw_check) identical to snap's for w1, w2, w3, plain = zero; `hot.sh` (`-DSOLID_SKIP_SELF=1
-DSOLID_HOT=1`) per-trial identical for w1, w2, w3.

**The classification (fresh draws, first difference with w2; the batch's coin flag: an early death's blast takes a
coin in the game).** 3+ set: 20 (14 without a loose coin, 6 with); 6-10 set: 20 (14 / 6). Mismatching and not dumped
before: 3+ 60 without coin, 119 with; 6-10 32 / 13.

| Kind | 3+ | 6-10 | Inputs (actor at update) | State |
|---|---|---|---|---|
| switch frame: a claw's take at 4,931 that the coins block | 7 (1 coin) | 1 | 082000000a, 2100800000, 0028000408, 0000002885, 2003200000, 0000080148, 0400a00011 (coin); 24408b0000 | **w3, exact** |
| switch frame: the crush segment on a coin's right edge | 4 | 1 (coin) | 0000900003, 0001018081, 0480140001, 0000380009; 015a308006 | w4/w5, not installed (above) |
| a death after 4,931 (the trial would have to run on) | 2 | 2 | 0002050801 and 0002050021 (4,946), 0430780901 (4,938), 244083a000 (4,945) | open (chamber) |
| a top tie at equal height: the model leaves the shape ridden last for another (the game keeps it, solid.md "Ties") | 2 | | 2022010001 P-switch 162 @3,152 (146's top / carrier 258's top, both 1,360), 0000510081 spring 140 @3,217 (176 / 180) | open (solid) |
| three Bob-ombs at one place: the same-place touch (game: 223 every 8 updates; model 221 / 222) | | 3 | 0420b20901, 24203a0901, 04207a0801 (221 @2,637) | open (hit.h `hit_bob_same_place` and the pair order) |
| a note-block launch or landing | 1 (coin) | 2 (1 coin) | 1200000400 221 @3,489 (vy 5.7 / 0); 2040860110 124 @2,957 (0 / 5.5125); 1a54104040 221 @2,809 (coin) | open (blocks) |
| a claw's hand / a claw takes a loose coin | 2 (coin) | 2 (coin) | 1400002041 228 @3,428, 0c80100001 228 @3,405; 1400a24800 228 @2,932, 1820002202 228 @2,933 | open (coins) |
| an item x off (1.5 = a carrier's step, or more) | | 3 (1 coin) | 0428780901 124 @2,895 (landing, game +1.5), 0029380905 108 @3,311 (x 5), 05070200c6 120 @3,327 (coin) | open |
| others, one each | 2 (coin) | 5 (1 coin) | 1600000010 222 @2,855 (y 4, coin), 0001200901 225 @2,854 (y 1, coin); 000300d285 170 @3,922 (y 10 at x 56), 001222c006 223 @3,792 (x 0.76, state 12), 0041121a81 126 @3,112 (held, x 1), 0488008900 238 @3,081 (x, y, vy, state equal: another field), 0420381901 181 @3,895 (vy 0 / 5.3125), 04c3500000 221 @2,784 (x 1, coin) | open |

So in the 3+ set without a coin, 10 of 14 were the switch frame (6 settled by w3, 4 by the crush segment), 2 were
deaths after 4,931 and 2 top ties; the 6-10 set is spread wider. With w3 the old dumps' half-ride kind is gone; of the 34 old
mismatches (classified at the start with snap: `cls_snap.txt`) the rest are the mach4 table's kinds as listed there.

## mach4 round (2026-11-15, night): touch lists, the side launch, the head exception, the claw's sensor order

Trees (`simwork/mach4/`): `snap` = HEAD 24f3bbd's sim folder (= 828232c's model); `w1`..`w4` cumulative; `w5` = snap +
this round's chamber.h / item.h / chamber_init.h (what is in the working tree now: the two changes that need solid.h /
bob.h fields are off until those land); `w6` = w5 + the Wanted edits (mach4 a, b) to solid.h and bob.h. `bench.sh <tag>
<tree>`, `tests.sh <tag> <tree>`, `classify.sh <root> names` (roots in `roots/<trace>`), `dbg*` = debug copies.

1. **The carrier's "do not throw" list takes every feet hit on its top, chosen or not** (read: main+0xe2b3c0's end
   calls main+0xe26fa0, which puts the shape in the query's first touch list +0x128 unless core+0x180 bit 0 is set; the
   end of each sweep main+0xe1cd80 calls every listed shape's callback through main+0xe24630: +0x378 feet = the carrier
   top's main+0x13db390; main+0xe19390 sets core+0x180 bit 0 for the first vertical pass only, l. 655, clears it at
   l. 690). chamber.h listed a spring only when its CHOSEN feet record was the carrier's top. 0400000482 at 4,066:
   spring 110 stepping off carrier 260 onto spring 128 (the carrier's top hit but not chosen): the game lists it
   (timer 10), so at 4,075 (timer 1) no throw; exact now. Counting the first vertical pass too was wrong (0400000482
   spring 128 at 3,374). Also the kind of hit_check's 2 list misses (0000441002 at 2,589: spring 110, seen in the
   model's trace). Needs `SolidHit.ftop` (`CH_LIST_TOUCH`, on when solid.h defines `SOLID_HAS_FTOP`).
2. **A P-switch or spring launched into something standing on it keeps its vy** (Wanted (d) of solid2; read
   main+0x1079e20 l. 136-240): the head flags and vy = 0 are skipped when the actor has a +0x6e8 resolver with +0x120
   bit 0 (springs and P-switches: 0x201, heap dump `runs/heap1_trace` for 229, 238, 251, 258, 260; Bob-ombs have none),
   vy + +0x258 (the ride's y step) > 6 (or +0xcfe bit 5: 0 in the dumps), and the chosen head record's owner has its
   own chosen feet record on one of this actor's shapes (core+0x198 = this actor). item.h `item_head_rider_keep`
   (`Item.r258`, `Item.onme[]` filled by chamber.h before the query; `ITEM_HEAD_RIDER_KEEP`). 0070128430 P-switch 180
   at 2,720 (rider 160 on its top, pressed against the ceiling): exact to the end. Not modelled: core+0x3c1 bit 0.
3. **A carrier's side throws a Bob-omb from inside the Bob-omb's own query** (read: main+0x137ffa0 = the side shapes'
   wall callback +0x388, main+0x13db8f0 the launch, main+0x128cae0, main+0x128c9f0; fn136 shows both entered): every side-sensor hit on a carrier side shape
   lists the shape (as 1); at the sweep's end the callback maps the sensor through main+0x2320460 {1, 0, 3, 2} (right
   sensor -> 1 = thrown left, left -> 0) and launches unless +0x2e4 != 0, +0x358 -> +8 == 0, vtable +0x1e8 refuses
   (main+0x128cae0: the hit phase's test, with +0x230 = the place being resolved, i.e. after the move, before the query),
   the actor is what the carrier stands on (+0x16c0) or in its recent list; then +0x2e4 = 2 and the throw (+0x1e0).
   04e2420220 Bob-omb 222 at 2,818: over the whole update it moved right +0.38 (the hit-phase test refuses: +0xc38 2),
   but at its query it was moving left (-2.11): the game throws it there; then claw 237's take at 2,819 is not undone
   by a throw (+0x2e4 1). Exact now. Items never get here (main+0xe20970 refuses the side shapes to their sensors);
   coins do (their sensors' mask words are 0) but are not handled (open). chamber.h `ch_side_launch` after
   `bob_collide` (the game throws inside the query; only the state-12 entry and +0x658 0x40000 / 0x80000 differ, and
   bob_collide's tail does not read them). Needs `SolidHit.stouch`, `Bob.stouch` (`CH_SIDE_LAUNCH`, on when
   `SOLID_HAS_FTOP` and `BOB_HAS_STOUCH` are defined). Not modelled: the carrier's own reaction (its speed, machine
   to Start), as for the hit-phase throw.
4. **The claws test the sensors in registration order** (hit.md "The order of the pairs": list +0x40 in update order;
   a candidate is replaced unless strictly nearer, so the later one wins a tie): items by the frame's update order,
   then Bob-ombs 225 .. 221 (chamber.h walked items by index, Bob-ombs 221 .. 225). 0028380901 at 2,845: Bob-ombs 221,
   222, 223 stacked at one place, the game's claw 237 takes 221; exact now (`CH_CLAW_ORDER`).

| Tree | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| snap (HEAD) | 4686 (93.7%) | 2720 (90.7%) | 896 (89.6%) |
| w1: 1 | 4689 (93.8%) | 2724 (90.8%) | 896 (89.6%) |
| w4: 1 + 2 + 3 + 4 | **4696 (93.9%)** | **2735 (91.2%)** | **908 (90.8%)** |
| w5 = snap + my files (2 + 4 on; 1, 3 off without the solid.h / bob.h fields) | 4688 (93.8%) | 2723 (90.8%) | 901 (90.1%) (plain; zero-init not run) |
| w6 = w5 + Wanted mach4 (a), (b) | 4696 (93.9%) | 2735 (91.2%) | 908 (90.8%) (per-trial identical to w4) |

**Merged onto ae938e4** (the speed round 3 commit changed chamber.h and solid.h during this round): the working tree's
chamber.h is my w5 chamber.h merged onto ae938e4's (one conflict, at the line-of-sight list's `#endif`; resolved);
item.h and chamber_init.h unchanged by that commit. `simwork/mach4/h0` = ae938e4's sim folder, `w7` = h0 + the working
tree's chamber.h / item.h / chamber_init.h, `w8` = w7 + Wanted (a), (b) (`wanted_mach4_solid.diff`,
`wanted_mach4_bob.diff`, against ae938e4). On those trees (plain = zero-init in every row):

| Tree (on ae938e4) | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| h0 = ae938e4 (per-trial identical to snap) | 4686 (93.7%) | 2720 (90.7%) | 896 (89.6%) |
| **w7 = the working tree** (2 + 4; per-trial identical to w5) | **4688 (93.8%)** | **2723 (90.8%)** | **901 (90.1%)** |
| **w8 = w7 + Wanted mach4 (a), (b)** (per-trial identical to w4) | **4696 (93.9%)** | **2735 (91.2%)** | **908 (90.8%)** |
| w8 built with `-DSOLID_SKIP_SELF=1 -DSOLID_HOT=1` (as chsearch.cu) | identical to w8, trial for trial | | |

No trial worse than h0 in either. Checkers (tests.sh) on w7 and w8: every line identical to h0's, plain = zero-init.

Against snap, w4 makes 10 / 15 / 12 trials exact and none worse. Plain = zero-init on the 3+ and 6-10 sets in every row.
Checkers (`tests.sh`: bob_check incl. the squash dumps, item_check, hit_check, coin_check, claw_check, plain and zero):
every line identical to snap's for w4.

**Classification with w4** (the dumps that exist: `runs/mach3cls_trace` 40, `mach2cls_trace` 59, `cls3d_trace` 30,
`cls610_trace` 24; `simwork/mach4/cls_*.txt`): exact to 4,930: 14 + 42 + 27 + 20 = 103 (three mach3cls inputs failed in
the game). First leave of the other 47:

| Kind | Inputs (actor at update) | Whose |
|---|---|---|
| **a claw takes a loose coin** (the game's +0x5f8 names a profile-75 coin; the model offers claws no coins) | 0400400111 (coin 303 @2,876), 1400020101 (295 @2,931), 1142086300 (407 @3,224), 0810081000 (399 @3,421), 0004002180 (505 @4,167), 1142006300 (412 @3,294) | **mine, next** |
| a thrown Bob-omb x 0.7..3.4 off: the game's is pushed out of a carrier's side face that moves with it (000010a008 222 @3,158: right sensor 0.7 inside carrier 258's left face at 3,157, both moving 1.5 left; game +0x658 0x42000, x = face - 7.9; model no wall) | **24c4700045 221 @2,675** (the coordinator's 11-block search candidate: model 5 deaths, game 0; dumped `runs/mach4cand_trace`; right sensor 0.87 inside carrier 258's left face at 2,674, both moving 1.5 left; game x 278.1 = 286 - 7.9, +0x658 0x42000), 000010a008 222 @3158, 0500000441 222 @4287, 2441820200 225 @4255, 0462080084 223 @3842, 0104012001 222 @2537, 2000402800 225 @2910 (only the first traced) | solid (the side ray against a moving face) |
| a held item on a rising spring, the half ride (vy -0.1875 / 0) | 0000400251 229 @3899, 0000023101 238 @4018, 0400510901 108 @3010, 0200050010 116 @2955, 0080110003 and 0012800021 229 @2863 | solid (Wanted, mach2) |
| a note-block launch or landing (5.7 / 5.5125 against 0) | 0004300400 223 @3474, 0402800008 114 @2888, 0600080800 229 @3347, 0542084290 224 @4273, 2240870200 126 @3405, 14a0420222 221 @3488 | blocks (bob.h) |
| an item at a wall (x 56 / 376) 4..8 px off in y | 0003004009 114 @3885, 0003007a85 112 @4869, 011222800e 238 @4561, 2200104003 136 @3263, 34a0420220 126 @2756, 24408b1000 229 @2855, 0020100441 229 @3507 | solid |
| an item at rest 0.9..3.8 px off in x | 0028012001 108 @3148, 0520780901 162 @3090, 0012328046 138 @2989, 0020083000 238 @2813 | not traced |
| a rising / thrown item's y (ulps .. 2 px) | 00108c0001 238 @3403, 10c8420008 166 @3379, 0a40000011 238 @2643, 2210118c40 140 @2830, 21125028c0 180 @4568 and 0420788901 162 @3160 (solid2's w5 rule) | solid |
| Bob-omb y / vy / x | 1400a10808 224 @3362, 34d0400210 224 @3830, 0504100001 225 @3553, 2460811410 224 @4153, 001220c010 224 @3762, 15a0000008 223 @4559 | bob / solid (not traced) |

New draws were not dumped this round (the coin kind was already the commonest of mine in the existing dumps).

**The coin as a claw candidate: what is known** (for the next step). It has the items' claw sensor (collider
actor+0x1ef8, (0, 16), half (16, 16), kind 3, mask 0x100000) and is registered by the same main+0x136bc50 (fn75
enters it), so its conditions are the items' (not +0x52a bits 3 / 4, +0x521 bit 2, states 3, 4, 5, 14, 15, 16). Held,
it hangs 22 below the hand (0810081000: hand y - coin y = 22 from 3,423; comp+0x20 = -22, seen). Its carry component
(actor+0x390) is a separate 0x48-byte heap object (main+0x1289424: `new`, +0x34 = 30.0), at actor + 0x8a08 in the coinL
dumps, outside the dumped record: comp+0x20 / +0x24 / +0x28 need a heap dump of a trial with a coin alive (e.g.
0810081000 at 3,421: `oracle.py <tag> --env LOCK_TRIAL_HEAPDUMP=... --env LOCK_TRIAL_HEAPDUMP_AT=3421 0810081000`) or
the parameter read. Not read: "can it be taken" for a coin (component vtable +0 = main+0x10be860 -> main+0x10bf3c0, the
same as items if the component class is the same: check its vtable in the heap dump), the coin's state 16 (Carried:
the enemy's main+0x10556a0 as for items?) and its let-go, the coin's life while held.

**Wanted from the parts (mach4; the exact edits measured in `simwork/mach4/w6`, diff against `snap`):**
- (a) **solid.h**: `#define SOLID_HAS_FTOP 1` before `typedef struct SolidHit`; two fields at the end of SolidHit,
  `uint64_t ftop;` (bit i: a feet cast outside the first vertical pass hit SolidTop i) and `uint32_t stouch[2];` (bit i:
  the right / left sensor's casts hit SolidSide i); `h->ftop = 0; h->stouch[0] = h->stouch[1] = 0;` where solid_query
  clears h; in solid_feet_cast after the top's crush bit: `if (!allow_pt && i < 64) h->ftop |= (uint64_t)1 << i;`
  (allow_pt is the `first` flag: the first vertical pass); in solid_side_one after the side's crush bit:
  `if (i < 32) h->stouch[d] |= 1u << i;`. Results otherwise identical.
- (b) **bob.h**: `#define BOB_HAS_STOUCH 1` before `typedef struct Bob`; `uint32_t stouch[2];` at the end of Bob;
  in bob_collide after its solid_query: `b->stouch[0] = h.stouch[0]; b->stouch[1] = h.stouch[1];`. chamber.h now
  zero-fills Bob fields past the init blobs (CH_INIT_BOB_SIZE may be <= sizeof(Bob)), so chamber_init.h need not be
  regenerated.
- (c) **solid.h, for the thrown-Bob-omb kind above**: a side sensor already inside a carrier's side face by less than
  the margin, moving with the face at the same speed, is pushed out in the game (000010a008 222 at 3,158); the model's
  solid_side_ray finds no crossing. Not read further (main+0xe2b3c0's thickness and "from behind" steps, or the
  trailing contact, main+0xe2e770 for boxes only?).

## mach3 round (2026-11-15, evening): item vertical events read

**Hand-over (mach3):** rates 92.4 / 84.2 / 74.5 -> **93.2 / 87.9 / 81.2** (w7), checkers unchanged, plain = zero. Next,
mine: (1) the carrier throw vs claw take decisions of the new table (0400000482 110 @4075, 0020100441 229 @3373,
04e2420220 222 @2819, 0028380901 221 @2846); (2) the three claw hands (0400400111 @2877, 1400020101 @2932,
1142086300 @3225; old: 0004002180 @4168); (3) the coin as a claw candidate (0810081000 @3421); (4) the 0xd81e60
remainders (enemy-class exception, held exit) and the writer of colobj +0x1034. Not done: claw_init, the drop
direction, the carrier update, running past 4,931. For solid: the wedged spring's head, the ceiling-pressed rider's
owner slot (Wanted).

Tree: HEAD (4276910 sim = facea23 sim; solid.h / bob.h as committed) plus this round's chamber.h / item.h /
item_check.c (w7 = the working tree's chamber.h, built with and without the new tile table: identical on the 3+ set); benchmarks in private copies `simwork/mach3/<tag>/` (`mk.sh`, `bench.sh <tag> <tree>`, `tests.sh <tag>
<tree> [cc flags]`, `classify.sh`, `dbg.c` = chamber_check with spring rider lists, `fl.py` = dump fields). Base
re-measured there: 92.4% / 84.2% / 74.5%. Checkers: every line identical to base, plain = zero, after every step.

1. **A spring's throw writes no vy to an item** [read: main+0x13b8eb8.., 0x128c950, 0x128c9d0]. The spring's own vy
   (5.5, or 2.75 from the ceiling probe 0x13b9dc0) is stored only for a rider whose kind byte +0x2b8 is 0 or 4; in this
   chamber springs, P-switches and coins are 5 and Bob-ombs 3 (all dumps), so it never happens. Then +0x1c8 (launch:
   only while held; vy = the rider's param table +0xd10 = 5.5 for items) if the rider's y is above the spring's, else
   +0x1d8 (let go: +0x524 bits 19 / 20 and +0x658 & 0x1cf cleared, vy untouched, also for a rider not held).
   chamber.h had set vy = 5.5 on every held item rider before choosing, so a let-go rider flew. 0000024018 spring 136 at
   3,581 (listed by spring 116, now on 229 beside 116 at the same y when 116 launches): game vy 0. Settles 0000120009.
2. **The head bump down a stack, main+0xd81e60 read in full** (functions.tsv; chamber.h `ch_stack_bump`,
   `ch_r258_neg`). The caller (main+0x12941e0) passes the bumper's feet owner; per owner: stop if it did not rise AND
   its +0x258 < 0; stop unless its head < the last owner's head (FLT_MAX for the first: no test against the bumper);
   vy > 0 -> 0; on to its feet owner. +0x258 (the ride step tops write into their riders) is zeroed by every actor's
   frame end (0 in every dumped record), so at the bump it is non-zero only when the
   owner's own top updated after it and before the bumper. The model stopped at every owner that did not rise:
   0012228046 at 3,365 (spring 138 against the ceiling on P-switch 170, which falls onto rising spring 142 this
   frame: the game's 142 stops) and 0045021a81 are exact now. Not modelled: the enemy-class exception (+0x524 &
   0x4000010 keeps vy), the held exit (+0x338 -> +0x10 set: the holder's +0x658 |= 0x20000000, stop).
   **Who bumps at all** [read: main+0x12941e0 before the call, vtable +0x348]: the caller needs the bumper's vtable
   +0x348 true: for springs and P-switches main+0x135abc0 = the +0x6e8 object's +0x20 (main+0x1380320: mode +0x148 ==
   0: a spring always, a P-switch only with its box on) or the collision object's byte +0x1034 == 0x24 (taken as the
   chosen feet shape's kind '$', a spring's top: seen in 0012228046 at 3,402, P-switch 170 with its box off on spring
   142 under the ceiling, and the game bumps; the byte's writer is not read); a Bob-omb's main+0x1077ef0 is false (no
   +0x6e8 object). chamber.h bumped for every item (`CH_BUMP_348`): 15a0000008 at 3,510, thrown P-switch 152 (box off)
   pressed between P-switch 162's top and the ceiling, the game's 162 keeps rising. With it 27 of the 59 old dumps are
   exact to 4,930 (21 at base, 24 with 1 + 2 only), among them three of the "8 px push-through" kind (0042100201,
   0012628100) and 04820a2000.
4. **+0x17ac, the spring-spring push's own flag** [read: the end of main+0x13b8430] is 1 whenever +0x658 bit 0 is set,
   cleared only by a valid feet record on a spring's top; chamber.h also required a feet record (`CH_17AC_READ`).
   0000024018 at 3,585 (springs 116 and 136 falling side by side, +0x658 = 7 from 229's hold) push apart in the game;
   with it 0000024018 and 03280000d0 are exact: 29 of the 59.
5. **A bug, not a rule: the spring pair list was capped at 32** pairs of every two springs, overlapping or not, so with
   nine or more springs the later pairs never pushed (04002251a5 at 2,649: springs 118 and 142 side by side on carrier
   260 with 13 springs in play; the game's +0x17a4 -+4.14). Now only overlapping pairs are listed (cap 96, then
   `CH_GU_PUSH`). 000300f285 and 04002251a5 exact: 31 of the 59. This mostly hurt the 6-10 block set.
3. The solid worker's two asks (solid.md top), both read there and checked against the code here: (a) a P-switch box's
   previous place is the owner's place at its previous update, registered or not (`CH_BOXPREV_PLACE`, item_check.c
   `BOXPREV_PLACE`); (b) the ride is added before the spring's push (main+0x8d7c70, the preExecute, runs before the
   update whose state 0 adds the push; `ITEM_RIDE_FIRST` in item.h). Checkers unchanged with both.

| Tree | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| base (HEAD) | 92.4% | 84.2% | 74.5% |
| w2: 1 + 2 | 92.7% | 84.9% | 75.1% |
| w6: 1 + 2 + 3 (a, b) + 4 + 5 + the +0x348 gate | **93.2%** | **87.3%** | **80.6%** |
| **w7: w6 + 6 (bounce pair order)** | **93.2%** | **87.9%** | **81.2%** |
| w6 without the +0x348 gate (`-DCH_BUMP_348=0`) | 93.2% | 87.3% (-1 trial) | 79.9% |
| w6 without 4 (`-DCH_17AC_READ=0`) | 93.1% | 86.9% | 78.9% |
| w6 without 3a (`-DCH_BOXPREV_PLACE=0`) | 92.7% | 85.3% | 77.8% |
| w6 without 3b (`-DITEM_RIDE_FIRST=0`) | 93.2% | 87.3% | 80.6% (identical: kept as read) |

Every row: plain = zero-init on the 3+ and 6-10 sets; tests.sh (bob_check, item_check incl. the squash dumps,
hit_check, coin_check, claw_check) identical to base, plain = zero. Note: someone else's working-tree edit to chamber.h
(the constant tile table `chamber_tiles.h`, speed only) is not in these trees.

**Classification (mach3)**: the 59 dumps of `runs/mach2cls_trace` re-run (`simwork/mach3/cls_old60.txt` base,
`cls_w2.txt` after 1 + 2). Of the vertical-event kind: 0000120009, 0012228046, 0045021a81 exact; 0000024018 moves on
to 3,586 (spring 116 x 1 px: the spring push); 0022780901 (176 at 3,493) and 1300210820 (156 at 3,319) are one case
for **solid.h**: a spring wedged at x 56 between the left wall and a P-switch's registered box (the P-switch rides a
thrown P-switch) gets the head flag in the game (0x1007103; the box's bottom rose past its feet) and its head bump then
stops the thrown P-switch at the bottom of the stack (vy 1.2 -> 0); the model's query gives 0x3005, no head
(`SOLID_HEAD_Y0=1` does not change it). "Wanted".

6. **P-switch bounces in the game's pair order, the last pair's bounce staying** (`CH_BOUNCE_ORDER`; hit.h's
   `hit_pair_key`, the Bob-omb the later collider at list place 104 - i): 0300280000 and 0120698800 at 2,621 (Bob-omb
   224 meets P-switches 178 (side) and 181 (top) in one phase; the game's 178 pair comes first so its side test still
   sees +0x2e0 = 0) exact. Taking the pairs in key order but keeping the FIRST bounce broke the drop phase (two
   parachuting Bob-ombs under one P-switch, 2,323 / 2,332, x 1.6 off in 40 of 97 dumps): every passing pair calls
   main+0x135c250, which overwrites the speed and vy, so the last call's enemy decides, and in pair order that is the
   lower serial, i.e. the old "first in serial order" rule was this rule seen from the other end.

**Classification with w6 (new draws, `runs/mach3cls_trace`, profiles 136, 28, 48, 49, 70, 36, 75 at 0x1800; 20 from
the 3+ set, 20 from the 6-10 set, none dumped before; 0810402001 and 1499400401 failed in the game; `clsnew3d.txt`,
`clsnew610.txt`, `clsnew_w7.txt`).** First leave of each (w7: + item 6):

| Kind | Inputs (actor at update) | Whose |
|---|---|---|
| exact to 4,930 (lost only at the switch) | 0502000004, and with 6: 0300280000, 0120698800 | chamber (4,931) |
| a carrier throw (vy 2.4, state 12) the game does not make, or a claw take instead | 0400000482 110 @4075, 0020100441 229 @3373, 04e2420220 Bob-omb 222 @2819 (game: claw take, state 16), 0028380901 221 @2846 (same) | hit (carrier throw / claw candidate order: mine, next) |
| a claw's hand far off | 0400400111 237 @2877, 1400020101 228 @2932, 1142086300 228 @3225 | claw (mine, not traced) |
| an item a few px off in y at rest or riding | 0a40000011 238 @2643, 0000023101 238 @4018 (held, vy -0.1875 / 0), 0080110003 229 @2863 (held on rising spring 238: the half ride, solid), 1404004081 229 @3354, 2640830080 229 @3347, 2200104003 136 @3223, 0003004009 114 @3885 (y 4) | solid / item |
| an item 8 px off (pushed through) | 0640004000 238 @2780 (y 8), 008800c000 136 @3202 (y 8), 0520780901 162 @3090 (x 3.8) | solid |
| an item at the right wall x 376 | 34a0420220 126 @2756 (y 5.5), 011222800e 238 @4561 (y 8) | solid |
| a note-block launch or landing (5.5125 / 5.7, 1360 / 1365.5) | 0402800008 114 @2888 (vy 5.5125 / 5.7), 0600080800 229 @3347 | blocks (bob.h) |
| a rising thrown item's vy | 0050100020 229 @3721 (0 / 4.2), 2441820200 126 @3121 (0 / 2.7), 00108c0001 238 @3403, 10c8420008 166 @3379 (y 0.08), 1400274800 148 @4680 (0.26 / 0) | solid (head) / item |
| Bob-omb x / y / vy | 000010a008 222 @3158, 0500000441 222 @4287, 34d0400210 224 @3830, 1400a10808 224 @3362 (vy -1.05 / 0), 22302ac040 225 @4129 (4.19 / 0), 0003007a85 223 @2807 (2.7 / 0) | bob / solid |
| a Bob-omb dead early in the model | 1820008194 222 @3764, 21125028c0 222 @3238 | bob / crush (not traced) |
| item x small | 0028012001 108 @3148 (x 1.8) | not traced |

So of the 38: 3 exact with 6, about 7 mine (4 carrier-throw / claw-take decisions, 3 claw hands), the rest the
collision query's (solid), blocks or Bob-omb parts. The old 59 with w7: 31 exact to 4,930 (21 at base).

**A new kind, the claw takes a loose coin** (0810081000 at 3,421: claw 228's candidate is coin 399 (profile 75, made
by an explosion at 3,322); the model offers claws no coins). The coin has the same claw sensor as the items: collider at
actor+0x1ef8, offset (0, 16), half (16, 16), kind 3, mask 0x100000 (coinL dumps, every record). Not modelled: when the
coin registers it, its carry component's offsets (comp+0x20 / +0x24, the keep distance), "can it be taken" for a coin,
and a held coin's update (its state 16). Until then such a trial is wrong from the take on.

## Where it stands (2026-11-15, mach2 switch frame): 92.4% / 84.2% / 74.5% (see "The switch frame")

## Where it stands (2026-11-15, mach2 round: claws, order, coin, links)

`simwork/mach2/bench.sh`, `tests.sh` (tests.sh now includes coin_check and the squash dumps; every checker identical to
the start of the round after every change, plain = zero):

| Change | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| start (cf6d8f3) | 87.4% | 69.0% | 64.9% |
| m1: the five below together | **89.7%** | **72.5%** | **68.9%** |
| m2: + the spring's scan and the claw sensor's registration as read | **89.8%** | **72.6%** | **68.9%** |
| ... with a coin in the game (m2) | 86.8% (250/288) | 64.5% (464/719) | 52.7% (69/131) |
| ... without (m2) | 90.0% (4239/4712) | 75.1% (1713/2281) | 71.3% (620/869) |

m1:
1. **The frame's order keys are the y's as the last frame left them** (main+0xd5f1f0 rebuilds the order list before
   any update; chamber.h sorted after the claws' pass 1 had moved the held items). 2028400828 at 3,131: claw 228's
   pass 1 lowered P-switch 166 below spring 118 (held by 237), the model updated 166 first and 118 met 166's box at its
   new place; the game's 118 still updates first and meets the box where 166 registered it last frame (hand 251.037).
   That input's claws are now exact to the end.
2. **A held Bob-omb that dies stays visible to its claw** (claw.md "A held Bob-omb that dies"): 0200100408 at 3,344.
3. **The explosion acts in 16 hit phases, D .. D + 15** (hit.md "The lifetime", corrected): 0200100408 at 3,360.
   0200100408 is now exact for every actor.
4. **The coin's Fall enter draws its direction again after a carrier's throw** (item.md "The loose coin").
5. **Rides through solid.h's `solid_ride`** (the box's top-face ride, not `L - pL`; as the solid worker asked) **and
   only while the rider's last query linked it** (item.md "The feet link"; `CH_FEET_LINK`): cls610 2000081941 and
   14a0401228 exact.
m2:
6. **The spring's rider scan as main+0x13b9a50 has it** (hit.md, corrected): items and coins are kind 5 (the enemy
   refusals), a listed kind-5 rider no longer held is held again (`CH_SPRING_KIND5`), riders must be linked.
7. **An item's claw sensor registered as main+0x136bc50 has it** (`CH_SENSOR_READ`): not with +0x52a bit 3 or 4,
   +0x521 bit 2, or state 3, 4, 5, 14, 15, 16.
Read and found right as it was: the hit pass's grid range (hit.md); the coin's creation order and place and the Fall
enter's values (item.md). Not modelled, written under "Wanted": the half ride onto a rising top (solid), the note-block
set-off at a = 14 by a sliding Bob-omb (bob / blocks).

**Classification with the m2 model** (new draws: 30 mismatches from the 3+ set, 30 from the 6-10 set, none dumped
before; `runs/mach2cls_trace` (profiles 136, 28, 48, 49, 70, 36, 75 at 0x1800), `simwork/mach2/pick.py`,
`classify.sh`, results `cls3d_a.txt`, `cls3d_b.txt`, `cls610_m.txt`). chamber_check compares to 4,930, so "exact to
4,930" means every actor bit-exact and the trial lost only at the switch.

| Kind (first leave) | 3+ (29 + ref 0000441002) | 6-10 (30) | Whose |
|---|---|---|---|
| **exact to 4,930; the crush on 4,931 differs** (death place 0.5..1.5 px off, or a death missed / extra) | **17**: 0988000000, 0441000000, 1008440001, 00c0002400, 0140090000, 0401120001, 0020032000, 0000018004, 00a8100000, 0000002231, 0003200001, 0042100201, 0000018049, 2000000446, 0000018409, 0800001803, 0000441002 | 3: 2000209006, 0052084034, 2c40810000 (game death at 4,943, after the model's end) | chamber / crush / solid (below) |
| an item a few px off (y 0.03..5.7, x 0.8..2) | 5: 0220000501 162 @3015, 0081201001 108 @4439, 0080280081 108 @3168, 0020083000 238 @2813, 0012800021 229 @2863 (held) | 11: 0420788901 162 @3160, 0070128430 180 @2720, 04820a2000 229 @2864, 10c601b000 140 @3344, 0045021a81 122 @3243, 0462080084 229 @3286, 03280000d0 120 @4597, 2460811410 116 @3663, 000300f285 132 @3687, 04002251a5 118 @2650, 14a0420222 238 @3376 (ulps) | item / solid |
| an item 8 px off in x (and ~8 in y): pushed through a box the other way | 0 | 4: 2214340304 238 @2504, 2420380001 108 @3789, 00122a8006 142 @4238, 0112228806 229 @2725 | solid |
| an item's vertical event differs (a launch, bounce or landing: vy 5.5 / 4.75 / 1.2 against 0) | 2: 0000120009 142 @3920, 0000024018 136 @3581 | 7: 15a0000008 162 @3510, 2210118c40 138 @2827, 1300210820 156 @3319, 0022780901 176 @3493, 0012228046 142 @3365, 24408b1000 181 @2853, 2240870200 126 @3405 | item / hit / blocks |
| a held item on a rising spring (vy -0.1875 against 0: the half ride) | 1: 0200050010 116 @2955 | 0 | solid (Wanted) |
| a claw's hand far off (a take or let-go the other claw-frame) | 2: 0004002180 237 @4168, 0810081000 228 @3422 | 0 | claw (not traced) |
| a Bob-omb x / y | 3: 0504100001 225 @3553 (y 1), 0104012001 222 @2534 (x 4.7, thrown), 2000402800 225 @2910 (x 0.8, thrown) | 5: 0a10601804 225 @3964 (held, y 1.6), 0d24c00015 224 @2740 (thrown, x 6.4), 1142006300 225 @3295 (claw let-go: state 16 / 0), 0012628100 225 @3121 (x 7.9), 20c8004010 222 @4368 (ulps) | bob / claw / solid |

**The commonest kind is new: the switch frame.** 377 of the 823 3+ mismatches (and 48 of 311 6-10) have the same
deaths on the same updates with a place more than 0.01 off at 4,931 (chamber_batch "count ... at 4931"). In the 17
dumped ones the model is exact to 4,930; most are Bob-ombs riding a carrier up the track's left side (x 70..97). Seen
(dumps): the game's dying Bob-omb gets **no ride at 4,931** (+0x674/+0x678 = 0) though it rode the carrier at 4,930 and
the carrier still moves; without the ride its x, y are the game's (e.g. 0988000000 224: 1,545.5 - 0.1875 =
1,545.3125). Not a rule: no ride for every Bob-omb at 4,931 gives 69.0% on the 3+ set (`-DCH_EXP_NORIDE_LAST`), no link
for a Bob-omb inside a new block at 4,930 fixes some y's and not the x's (`-DCH_EXP_NOLINK_BLOCK`; both off by default).
The likely cause (not read): the track P-switch flips the coins in its update at 4,930, before the Bob-ombs' queries, so
their 4,930 queries already meet the new blocks (no carrier link, pushes); the model only tests the blocks at 4,931
(crush.md). The model of the switch frame needs the flip's blocks in the 4,930 queries (solid.h static shapes that
appear) and the crush test where main+0x1290e30 makes it. Also: deaths after 4,931 (2c40810000: 4,943) are outside the
model.

**Also seen:** the enum5 / in3d game results are the oracle's (0000441002: the model equals the oracle dump to 4,930;
the batch's mismatch is the 4,931 place), so the benchmark reference is fine.

## The switch frame (2026-11-15, mach2 second task)

**(a) When the world flips** [main+0x16c2c70 0x16c4a1c..; heap dumps
`runs/heapflip/heap_4930.bin`, `heap_4931.bin` of 0000000000@901, read with `simwork/mach2/py/flip.py`]: the track
P-switch's press in its update at 4,930 only sets the request `*(main+0x2bf8d58)+0x29` (main+0x13d7300); at the end of
4,930 the object reads +0x28 = 0, +0x29 = 1. The course update's switch handler turns it into +0x28 = 1, +0x20 = 540
**before the actors of 4,931** (end of 4,931: +0x28 = 1, +0x20 = 539, and the crushes happen in 4,931's updates). So
no query of 4,930 sees a block; every update of 4,931 does.

**(b) What makes a coin a block** [main+0xe25b80; heap dumps]: nothing in the
grid changes. Each coin tile is a class-B tile shape (+0x288 set) with its own word kind 5 (0x00000005 / 0x08000005),
refused to every chamber sensor. Every collision reads the kind word through main+0xe25b80: while +0x28 is set, kind 5
sub 0 answers the area's word at +76 = **0x08100008** (kind 8, attribute 0x100000: a solid tile like the walls). So
the coin tiles are solid tiles for every query of 4,931 (and 540 frames on).

**(c) Why the dying Bob-omb got no ride: not the blocks in its query but what it stood on.** Long dumps
(`runs/mach2sw_trace`, `mach2ps_trace`, `simwork/mach2/py/ridechk.py`): 0988000000 Bob-omb 224's feet record names
**P-switch 156** (riding carrier 258 up the left side via P-switch 166), and at 4,931 156 is itself crushed in its own
update (state 4, +0x524 bit 4), before 224 updates; a dead item carries nobody. Springs and P-switches have the same
crush object as the Bob-omb (main+0xd853f0 in main+0x1290e30, after the move, before the query; vtable main+0x28c5118)
with their own boxes `*(*(obj+0x10)+0x248)`: **spring bottom 5 / top 9 / half-width 8, P-switch 5 / 8 / 8** (Bob-omb
3 / 8 / 7.9). And a crushed spring lets its riders go after its base update (+0x521 bit 2; item.md's read of
main+0x13b8430: vtable +0x1d8 = main+0x128c9d0): 00c0002400 Bob-omb 221, held by spring 238, walks again at 4,931.

**Measured on one snapshot** (`simwork/mach2/snap/`, the tree of 16:02 with the solid worker's solid.h of 15:58;
the 15:49 numbers in the hand-over below were taken across that edit and are superseded): item crush on 91.8% / 81.2%
/ 73.5%, off 89.9% / 72.8% / 70.2%; no spring crush, or no riders' release: 75.0% on the 3+ set (both needed); plain =
zero. Of the 377 switch-frame mismatches 233 exact; against "off" 253 trials better, 2 worse (020000002d,
020000080d: the crushed spring had its launch flag set, so its riders are thrown as usual (vy 5.5), not let go:
main+0x13b8430 throws with the flag, lets go only without it; fixed, both exact). Then **the blocks in the queries**
(`CH_SWITCH_BLOCKS`): on 4,931 a 16 x 16 SolidBox per coin still present goes into every actor's shapes, so an item
not crushed is stopped by a block in its own query (its riders' rides follow); the Bob-ombs' crush comes before their
query and nothing queries after 4,931, so no earlier update needs them. On the 20 dumped inputs 17 exact (16
without the blocks). Benchmarks (`simwork/mach2/snap2/`, one snapshot, plain = zero on the 3+ set): **92.4% / 84.2% / 74.5%** (first
5,000 / 3+ / 6-10); with a coin in the game 89.6% / - / 58.8%. Without the blocks the 3+ set is 82.1%; the blocks make
64 trials better, 1 worse. **Of the 377 switch-frame mismatches of the 3+ set, 312 are now exact.** The blocks are a
stand-in for solid.h's static tiles (SolidBox: a feet hit on one reads as "on an actor's box"; harmless on the last
update, but the right home is the static casts: "Wanted").

**Model** (chamber.h `ch_crush_box`, `CH_ITEM_CRUSH`): on 4,931 each spring and P-switch, in its frame order, after
its move and before its query, takes crush.md's test with its own box against the remaining coins (squashable as the
Bob-omb: not +0x520 bit 10, +0x524 & 0x2400010, states 7, 11, 13, 14); a crushed item is out of play (no explosion,
no count, its shapes gone, so its riders get no ride), and a crushed spring lets its riders go. The Bob-ombs' crush
test is unchanged. The coin blocks themselves are **not** needed in any query the model runs: nothing queries after the
crush on 4,931 (the trial ends), and nothing of 4,930 sees them. On the 20 dumped switch-frame inputs: 15 exact (were
0). Left: 0441000000 223 (x 0.11, y 0.6), 0140090000 221 (y 0.65), 0003200001 221 (game crushes, model not), and two
game deaths after the model's end (0042100201 at 4,942, 2c40810000 at 4,943: the trial would have to run on).
Not done: a loose coin's crush on 4,931 (its box not read; coins are rare then).

## Hand-over (2026-11-15, mach2 switch-frame task)

Done: (a), (b), (c) above, read and checked on dumps; the model change `CH_ITEM_CRUSH` (with `CH_ITEM_CRUSH_SPRING`,
`CH_SPRING_RELEASE`, all default 1) in chamber.h `ch_item_update` / `ch_crush_box`. Checkers unchanged (tests.sh m3:
identical). Measured with the tree of 15:49 (before the solid worker's solid.h edit of 15:58): 91.4% / 78.8% / 70.9%
(from 89.8 / 72.6 / 68.9); 226 of the 377 switch-frame mismatches of the 3+ set exact. **Caution:** solid.h changed at
15:58 under the run; the comparison on one snapshot (`simwork/mach2/snap/`, binaries cb_on / cb_off / cb_nospring /
cb_norelease, results r3_*, r5_*, r6_*) is the one to trust: see the numbers below when filled in. On the same
snapshot one input (0a00000004) went from "0 deaths" (15:49 tree) to exact (16:02 tree), so the 94 "newly wrong"
counted against the 15:49 tree were the solid edit's or a mix: recheck against the snapshot's cb_off.
Next: the five left of the 20 dumped (0441000000, 0140090000, 0003200001; two game deaths after 4,931: running the
trial on to a later end needs the blocks in the queries, i.e. a solid.h change: "Wanted"); a loose coin's crush box.

## Hand-over (2026-11-15, mach2 round)

Done: the two named claw frames (order keys; the dead held Bob-omb), the grid range (right as it was), the explosion's
16 phases, the coin's creation and Fall enter read (one fix: the re-entry draw), the feet link and `solid_ride` for every
ride, the spring scan and the claw sensor registration as read, the classification above. Checkers unchanged all round;
rates 87.4 / 69.0 / 64.9 -> 89.8 / 72.6 / 68.9. Tools: `simwork/mach2/tests.sh` (now with coin_check and the squash
dumps), `bench.sh`, `pick.py`, `classify.sh`, `py/fld.py` (fields of a dump per update), `py/link.py` (the collision
core's link fields), chamber_check's `CHTRACE=<from>:<to>` (the model inside each frame: claws' halves, items, Bob-ombs,
each item's query) and the `CH_TRACE`, `ITEM_TRACE_HIT`, `CH_DEBUG_RIDE` hooks (no-ops by default).
Next, in order: (1) the switch frame (above; with the solid worker: the new blocks in the 4,930 queries); (2) the
item "vertical event" kind (9 of 60; trace one each of 0000120009 and 15a0000008); (3) the 8-px push-through kind
(solid); (4) the two claw-hand cases (0004002180, 0810081000); (5) open from the list: the false Bob-omb touch
(0000000000 at 3,736; the chamber's touch rule is in main+0x11ff860's non-damage path, not the style-4 block at
main+0x12012c0), the carrier list's two misses, claw_init (main+0x13e7780), the drop direction at 2,197, the carrier
update main+0x13da5d0 (all still taken from dumps / not read this round).

## Where it stands (2026-11-15, coin round)

**The loose coin (profile 75) is modelled** (item.md "The loose coin"; item.h `item_coin_*`, chamber.h
`ch_coin_spawn` / `ch_coin_update`, `Trial.coin[]`, `Trial.rng`): an explosion before the switch makes one coin actor
per coin tile it takes (in the explosion's tile order), each drawing 4 numbers of the gameplay random generator
(`CH_RNG0`, the oracle's fork state); the coins update after the items and carriers, newest first, before the
Bob-ombs; springs take them as enemy riders (bits 48.. of `ChItem.riders`) and launch them at 4.6, carriers throw them
(hit phase, `ChHit` kind 2), note blocks hold and launch them (4.6; rider bit 5 + nitem + k), they live 300 updates
or until squashed. `coin_check.c`: all 6 dumped coins exact one-step and free-running to their end (1,509 updates).
No give-up added (CH_GU_COINEV: more than 15 coins; never seen). `CH_COINS 0` turns the coins off.

`simwork/coin/bench.sh` (plain = zero on the 3+ set; checkers unchanged on every test of tests.sh):

| | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| before (0af6eeb) | 86.7% | 65.6% | 64.7% |
| ... with a coin in the game | 72.9% (210/288) | 46.6% (335/719) | 48.9% (64/131) |
| ... without | 87.6% (4127/4712) | 71.6% (1634/2281) | 67.1% (583/869) |
| **with the coins** | **87.4%** | **69.0%** | **64.9%** |
| ... with a coin in the game | 84.4% (243/288) | 60.5% (435/719) | 50.4% (66/131) |
| ... without | 87.6% (unchanged) | 71.6% (unchanged) | 67.1% (unchanged) |

**Classification with the coin model** (the existing dumps re-run, not new draws: cls3d 28 dumped, cls610 26;
`simwork/coin/cls3d.txt`, `cls610.txt`, made with `simwork/chamber/classify3d.sh` / `classify610.sh` and this
round's chamber_check). Exact now: 17 of 28 (cls3d), 6 of 26 (cls610). First leave of the rest:

| Kind | Inputs (actor at update) | Whose |
|---|---|---|
| an item riding a moving P-switch (state 0, on its top) one ulp off in x (item.md "The ride on a sliding P-switch") | 0042108000 238 @3269, 0006b10804 112 @2835, 2201000080 172 @4016, and by the same look (x / y equal to 6 digits, item at rest on a top) 0042010080 238, 0400480100 229, 1402000004 229, 2000000860 120, 2040800004 229, 0012208026 138, 0012238006 112, 0052228006 229, 0220204030 136, 0542084290 126, 1080117803 108, 15a0400220 Bob-omb 223 (not traced) | solid / item (ride rounding) |
| a claw-held item 0.14 to 1.5 px off (state 16) | 0000400251 229 @3899, 0c40002000 134 @3115, 0020a05180 238 @4487, 14a0401228 118 @4349, 2000081941 229 @4494, 0400510901 108 @3010 | claw / item |
| an item 1 to 8 px off | 1001004101 238 @4861 (y 3.45), 1010000241 238 @2504 (x 6.3, y 8), 0012328046 138 @2989 (x 1.1), 109d020202 238 @3354 (x 0.9), 002600cc80 122 @4343 (y 0.04) | item / solid |
| a Bob-omb launched by a note block in the model, not in the game (sliding, state 12) | 0004300400 223 @3474 | bob / blocks |
| Bob-omb x / y | 001220c010 225 @2517 (x 0.3), 0821082402 224 @3760 (x 5.4, y 8), 0d40000600 223 @2914 (x 1.5 at the ceiling) | bob / solid |

On the coin trials of hit2coin: 002a01110f now leaves at 4,448 (was 4,044, the coin): Bob-omb 221 thrown (state 12)
riding spring 140 into the one-way ceiling, the game's moves 10.2 px right, the model's 2.2 with a ceiling flag
(solid / bob). 0200100408 leaves at 3,344 (claw 237's hand where its held Bob-omb 221 died the update before: claw).

("A coin in the game": one of the game's early deaths, by its logged place, takes a coin by crush.h's cr_blast;
chamber_batch now prints the split.)

## Where it stands (2026-11-15, hit2 round)

`simwork/hit2/bench.sh` on the tree after 2b475d0 (plain = zero-init on the 3+ set; checkers unchanged):

| Change | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| 2b475d0 (the coin refusal off) | 83.2% | 62.3% | 62.8% |
| the claw's line of sight from solid.h (`solid_los_blocked` over `ch_shapes`; `CH_LOS_SOLID`) | 83.2% (+1 trial) | 62.3% | 62.8% |
| ... and the Bob-omb touch's vertical test as the code has it outside 3D World: box bottoms within 8 (hit.md "The touch rule's vertical test"; `HIT_TOUCH_PUSHY=0`) | **86.7%** | **65.6%** | **64.7%** |
| (not kept on) `CH_GU_COIN`: refuse a trial whose early explosion takes a coin | 84.0% of 4,704 (296 refused) | 66.8% of 2,304 (696) | 65.2% of 866 (134) |

The blast rule is the model's (hit.md "read to the end of case 6"); the two overnight inputs leave the game through an
unmodelled loose-coin actor (002a01110f) and a held-spring frame at 3,131 (2028400828): "Wanted from the parts".

## Where it stands (2026-11-17, seventh round)

Three benchmarks now (`simwork/chamber/bench.sh`): the first 5,000 inputs of enum5, the first 3,000 with 3+ game
deaths, and **1,000 inputs of 6 to 10 blocks** from `batch/night1.trials.jsonl` (`CHB_FILE=...night1.trials.jsonl
CHB_MINB=6 CHB_MAXB=10 chamber_batch.py 1000`; trials that ended before 4,931 are skipped), closer to what the
search draws.

| Change | first 5,000 | 3+ deaths | 6-10 blocks |
|---|---|---|---|
| 2fbc2a7 (committed) | 73.0% | 39.3% | 28.5% |
| a spring's rider search also counts a Bob-omb whose feet record (hit_owner[3]) is on it when the head won its query (cls3d 000000d003 222 on 229 at 2,898, from the collision worker) | 73.4% | 40.8% | 31.8% |
| Bob-omb against Bob-omb: a Bob-omb's partners taken newest first (cls610 0012328046: 221, 222, 223 stacked; the game gives the same-place bit to 221 and 222, not 223) | 74.7% | 42.3% | 32.9% |
| ... and a Bob-omb's callback does nothing once its +0x528 bit 27 is set in the phase (the same input, 2,519..2,538: the push touch with 224 keeps the same-place rule from running) | 74.9% | 42.6% | 33.3% |
| a P-switch's bounce: every enemy that passes the test gets its +0x2e0, the item bounces once (the first in serial order) (cls610 0006b10804: Bob-ombs 221 and 222 stacked both get 25 at 2,758, so the side bounce at 2,763 is refused in the game) | **76.0%** | **44.0%** | **36.0%** |

Read for (1), main+0x11ff860 (the Bob-omb's hit callback), the part that leads to the two touch rules: it runs only
while the Bob-omb's +0x528 bit 27 is clear and |vx| > 0.001 (main+0x2319504) (so once a pair has set bit 27 its
other pairs do nothing in that phase); a team / game-style test (main+0x2c57d58 ... +0x1c == 4, the vtable +600
group through the table main+0x23c6810); no touch if either stands on the other (each one's rider list +0x6e8 ->
+0x300 named against the other); the vertical test: for box shapes the other's bottom minus its own top, |that| >= 4
(otherwise no touch); then the push rule and the same-place rule (hit.h). The timer is at +0x2a8 of the Bob-omb's
state object (actor+0x6b0), set to 8 by the same-place rule whether or not it set the bits; the countdown is not in
the decompiled set (taken in the Bob-omb's update). With the two orders above the firing times of cls610 0012328046
are right except a phase of one update from 2,726 (game 2,725, 2,733, 2,741); the gaps of 21 and 10 are the push
rule running instead (bit 27 set first), as the read says.
Tried and dropped: every bounce applied to the item (58.0 / 22.6 / 15.7).

**00a8013010** (dumped, `runs/one00a8_trace`): first difference at 3,240, P-switch 162 against the right wall (x
376: the game's stays at 376 with +0x658 0x7000 / 0x5000; the model's moves to 377.49 with 0x1000), so its crushes on
4,930 do not happen in the model. A tile-wall case for the collision worker (below).


Tried and dropped: the same-place timer 7 instead of 8 (72.9 / 40.6 / 31.6); a claw-carried Bob-omb meeting no
other Bob-omb (22.9% / 4.5%).

**The 6-10 block sample (cls610)**: 24 mismatches of the 28.5% model dumped (`runs/cls610_trace`, `classify610.sh`,
`why610.sh`); with the model at 74.9 / 42.6 / 33.3 none is exact yet. First leave: a Bob-omb turning one update off
(x 1 px: 110010c240 2,687, 0012328046 2,744, 0400510901 2,751, 0821082402 3,746: Bob-omb touches, the same-place
rule's phase; mine), a P-switch bounce variant (the model's side bounce, vy 0.8, where the game keeps the top bounce,
1.75: 0006b10804 180 at 2,763, 109d020202 172 at 2,949, 2040860008 160 at 4,596; mine), a thrown item landing (state
12: 24408b0010 181 at 2,439, 0020a05180 122 at 3,093, 000a288830 238, 0012208026 238; item), items at rest a few px
off (0052228006, 1080117803, 0542084290, 14a0401228, 0020380b01), Bob-ombs (001220c010 223 at 2,517 x 5 px,
0012238006 225, 002600cc80 224, 0d40000600 223 at 2,914, 0220204030, 2041030800), a held spring (2000081941),
15a0400220 118 rising stopped.



On 6-10 blocks by game deaths: 0: 43.8%, 1: 22.7%, 2: 20.2%, 3: 14.3% (at 28.5%).

## Where it stands (2026-11-17, sixth round)

Parts stable (a9280c5). Both benchmarks after each change (`simwork/chamber/bench.sh <tag> [cc flags]` builds plain
and zero, runs both, and says if the two builds differ; they never did):

| Change | first 5,000 | 3+ deaths |
|---|---|---|
| a9280c5 (committed) | 46.6% | 13.2% |
| the head bump passed down a stack (`ch_stack_bump`: item.h `item_bumps_below` / `item_stack_bump` after an item's collision, down the chain of feet owners while each rose; the +0x258 test taken as true) | 50.7% | 17.9% |
| a claw-held P-switch has its box on, its top off (`CH_HELD_BOX`; cls40 0100000028, cls3d 000c000025 / 1009000008: the other claw's held thing stops against it) | 59.4% | 24.2% |
| no head bump from a Bob-omb bumper (tried: cls3d 0000010b01, Bob-omb 225's head hits on 2,705 while on spring 130, and the game's spring keeps vy 3.25) | 64.2% | 29.4% |
| the claw's second half gets a held Bob-omb's +0x304 = its x before its own move this frame (`bob_px`; it was given the x after: cls3d 0800010204 221 at 3,099, a held Bob-omb pushed by a wall) | **67.6%** | **32.7%** |

**Caution again:** the collision worker's uncommitted bob.h / item.h edits (21 lines) were in the working tree during
the last rows. With this chamber.h and the parts as committed in a9280c5: **60.4%** (first 5,000) and **23.9%** (3+);
with the working-tree parts 67.6% / 32.7%.

`owner_on`: filled as the owner's `on_id` (top or box, its last query; 0 for a tile or nothing), which is this frame's
if the owner updated already and last frame's if not. Taking it out drops the 3+ set to 0.2%; zeroing it for
claw-held owners changes nothing.

All six reference trials are exact for every actor through 4,931 (deaths 2, 0, 2, 4, 3, 3 as the game).

The 3+ sample (cls3d, 29 dumped) with this model: 8 exact; of the 21 left, the first leave is: a Bob-omb at 1,556
where the game has 1,552.1 with a ceiling flag (4: 000000d003, 2200001001, 0000010b01, 0800000106; solid), a Bob-omb
starting to walk one update early after a launch (2: 2201000080, 1001004101; bob), a claw-held item a fraction off
(2: 0c40002000, 0000400251), a thrown item landing on row 83 1 px off in x (2: 0400201101, 2000222001), one each of
the rest (the drop-phase spring 126 at 2,323, a Bob-omb touch at 2,598, items at rest a few px off).

## Where it stands (2026-11-16, fifth round)

Two benchmarks now: the first 5,000 inputs, and the first 3,000 inputs where the game kills three or more parachute
Bob-ombs (`chamber_batch.py 3000 0 3`; the trials a win needs). chamber_batch prints the exact rate by the game's
number of deaths and by blocks hit.

| Change | first 5,000 | 3+ deaths |
|---|---|---|
| start of the round (37.4% committed) | 37.4% | 8.5% |
| +0x530 bit 5 for the claw's take test: a spring stood on the item at its last update | 39.7% | 10.2% |
| a P-switch held by a claw does not bounce off a Bob-omb (0 of 192 game bounces in 25 cls40 dumps were held) | 40.5% | 10.0% |
| a Bob-omb's last claw kept like an item's (set on the let-go, forgotten by distance after its update; claw.md): a claw cannot take back the Bob-omb it just dropped (cls40 2040000020 at 3,311) | **46.6%** | **13.2%** |

**Caution on the table:** it was measured against the part files as they were in the working tree, and the collision
worker's uncommitted solid.* / item.* edits changed under it. With this round's chamber.h / hit.h and the parts as
committed (HEAD) the final state is **42.4%** (first 5,000) and **10.8%** (3+); with the working-tree parts 46.6% / 13.2%.

By the game's deaths (first 5,000, at 40.5%): 0: 55.2%, 1: 35.9%, 2: 24.6%, 3: 27.9%, 4: 1 of 5. On the 3+ set: 3: 9.8%,
4: 10.8%, 5: 6 of 11. By blocks: 4 blocks 12%, 5 blocks 6% (3+ set).

**The classification on 3+ deaths (cls3d)**: 30 mismatches drawn from the 3+ set at 40.5%, dumped (`runs/cls3d_trace`;
0020040105 failed in the game), classified with the model at 46.6% (`simwork/chamber/classify3d.sh`, `why3d.sh`). One
is now exact; the first leave of the other 28:

| Kind | Inputs | Whose |
|---|---|---|
| a thrown item (state 12) that lands on a top pops up on the next update (vy 2.0 for a spring; 1.75 for P-switches 150 / 152) | 6: 0004300400, 2000222001, 0048012001, 0400201101, 0c40002000, 0800000431 | item.h |
| a Bob-omb at y 1,556 in the model, 1,552.1 in the game (the game's has +0x658 0x2000000: a ceiling) | 4: 000000d003, 0800000106, 2200001001, 0000010b01 | solid.h |
| a claw-held thing is stopped by a wall in the game (+0x658 0x1000 / 0x6000), not in the model | 3: 1009000008 (Bob-omb 221 at 3,127), 000c000025 and 000c000805 (spring 238 at 3,131) | claw / item / bob |
| a rising item stopped (vy -> 0) under another | 2: 2000400c01, 0800003003 (and 0000400251, held) | open |
| the drop-phase P-switch under a spring (2,209) | 2: 1010000241, 0800010204 | item.h |
| a Bob-omb with vx 0 after a launch starts walking one update early (vx 0.5) | 2: 2201000080, 1001004101 | bob.h |
| a Bob-omb touch the game does not make | 1: 0042108000 (221 at 2,598) | hit (mine) |
| one each: 0400002100 (238 thrown, x), 2000000860 (ride), 0080902001 (Bob-omb head hit), 0400480100 (229), 1402000004, 2040800004, 0042010080 (Bob-omb x) | 7 | various |

**+0x530 bit 5** (claw.md "Can it be taken": must be 0). From the dumps: it is set while a spring stands on the item
(its top or box) and goes one update after the spring leaves (cls40 0840000004: spring 229 on spring 238 from 2,803,
leaves on 2,812, the bit is gone on 2,813); so `ChItem.srode` = a spring stood on it at the end of the last frame (the
item's own update reads its riders' feet records of the update before). Bit 6 is the same for a P-switch rider,
bits 4 / 2 an enemy's landing and the 10 updates after (not used by the take test). The writer is not read. Of the
three false takes, 0840000004 is now exact, 0100008004 leaves later (3,151); 2040000020 (a Bob-omb, +0x530 = 0) is
something else.

**The classification (cls40)**: 40 inputs drawn at random from the mismatches of the first 5,000 (at 25.5%), dumped
from the game (`runs/cls40_trace`, `oracle.py cls40 --dump 136,28,48,49,70,36 --len 0x1800`; one, 0020080040, failed
in the game), run with `chamber_check -root simwork/chamber/clsroot` (scripts `simwork/chamber/classify.sh`, `why.sh`).
With this round's model 5 of the 39 are exact; the first leave of the other 34:

| Kind | Inputs | Whose |
|---|---|---|
| a P-switch carrying a spring rises into the ceiling just after the drop (2,209; spring and P-switch in one column) | 5: 0010000202, 0010400008, 0010000210, 0040000810, 0080200004 | item.h |
| note blocks: a Bob-omb or item sliding (state 12) or landing on row 83 loses or keeps the note-block contact unlike the game (launched 5.5 / 5.7 or not) | 6: 0041000002, 0080010001, 2000000104, 0140000020, 0202000008, 0110000020 | bob.h / item.h / blocks |
| a Bob-omb on row 83 jumps 4 to 8.5 px sideways in one update (+0x658 0x1000 / 0x2000 side contact; the game does not move) | 4: 0010000180, 0010000040, 0000084080, 0000082020, 1000000014 (5 with the repeat) | solid.h |
| the claw takes what the game's claw does not | 3: 0840000004 (spring 238 thrown 3 updates earlier), 0100008004 (P-switch 156), 2040000020 (Bob-omb 224) | claw / hit (mine): +0x530 bit 5 |
| a P-switch bounce the game does not make | 3: 0010010080 (held by a claw), 0100000028 and 0100000808 (the game's Bob-omb hits 156's box with its head instead) | hit / item |
| spring-spring push the game does not make | 3: 0020020004, 2000004080, 0000005000 | **fixed** (+0x17ac) |
| Bob-omb touch the game makes | 2: 0000006040, 0010000040 at 2,940 | **fixed** (same-place rule) |
| a thrown Bob-omb's touch (pair order) | 1: 0000810008 | hit (pair order) |
| explosion | 1: 0408000004 | **was the checker** (knocked-out Bob-ombs now compared as state 4) |
| an item rising under another item stopped (vy -> 0) by a hit-pass event | 1: 0000000844 (112 at 3,919); also 0110820000 at 4,431 | hit (handler not found) |
| others, one each: a thrown spring landing on a P-switch's top pops up (0004200002 229 at 2,392, vy 2.0); a claw-held spring riding another (0100000050); a claw-held spring's x (0100040004); a ceiling flag 0x2000000 (0000041010); ride ulps (2000000210) | 5 | item / claw / solid |

**The claw's take test needs +0x530 bit 5** (claw.md "Can it be taken": "+0x530 bit 5 == 0"). The three false takes
all have it set (0x25 / 0x35) in the game; the model does not keep +0x530. What it is, from the dumps (cls40
0840000004, 0100008004): bit 4 is set on an update of a contact event and bit 2 for the 10 updates after it (0x15,
then 0x5 x 9, then 0x1); bit 5 (and bit 6 on some) comes with some of those events, e.g. a spring thrown by a carrier
(238 at 2,803: 0x35, 0x25 to 2,812), and stays on a P-switch for tens of updates at a time (156: 3,061..3,105,
3,132..3,365). Its writer is not read yet; next.

**Stage (c), first 5,000 inputs: 35.6% exact** (1,781; the count in 2,647 = 52.9%), no give-ups, plain = zero =
pattern builds. Steps of this round (each rerun on the 5,000):

| Change | Exact |
|---|---|
| start of the round (e35ea31) | 25.5% |
| the claw's line of sight also sees registered P-switch boxes (four faces; never the candidate's own) | 27.2% |
| a rider held by another spring still goes into a spring's list (hit.h `hit_spring_list`): the first spring to launch throws it | 30.6% |
| a P-switch's top is a shape only while its box is off (box_mode 1; item.md) | 32.2% |
| the note-block bounce actors (profile 36) update after the claws' pass 1 (profile 28), not before | 35.6% |

Stage (a): 0000000000, 0000000001, 0000080000, 1001000041 and 0000441002 are exact for every actor through 4,931
(deaths 2, 0, 2, 4, 3 as the game); 0110820000 leaves at 4,375 (below, collision).

**The uninitialised read (fixed).** chamber.h's `ch_shapes` never set `SolidTop.upd` (added to solid.h for the
equal-height tie rule), so the feet query compared stack garbage: plain and `-ftrivial-auto-var-init=zero` builds
differed on 297 of 6,000 inputs (71 of 1,500 with only that line taken out again). `upd` is now the owner's rank in
the frame's update order (`Trial.rank_item / rank_car`, set from `ch_order`). Plain, zero and pattern builds of
chsearch now give identical result words on the 6,000 inputs (`run n=6000 batch=6000 dens=0 seed=7 dump=6000`), and
bob_check, item_check, hit_check, chamber_check and chamber_batch give byte-identical output plain and zero.
**Build every checker both ways; a difference is a bug.**

**This round's model changes:** the ride is `solid_top_ride` with the rider's gx, gy (the box step when on_box) for
items and Bob-ombs, as in item.h / bob.h; `chamber_init.h` regenerated; `bob_ev_claw_release` does nothing to a
Bob-omb no longer in state 16 (a carrier threw it out of the hand in the hit phase before the claw's let-go: the
game keeps state 12; before, the model set state 0 and the Bob-omb lost the throw's 3.0 / decay 0.07 speed).

**Stage (a) at the start of the third round, hit.h decisions** (first difference per kind):

| Trial | Bob-ombs | items | claws | carriers | deaths model / game |
|---|---|---|---|---|---|
| 0000000000 | exact | exact | exact | exact | 2 / 2 |
| 0000000001 | exact | exact | exact | exact | 0 / 0 |
| 0000080000 | exact | exact | exact | exact | 2 / 2 |
| 1001000041 | 3963 (222: no touch bit, game has bit 27 from 3964) | 4289 (229) | 4263 (228) | exact | 1 / 4 |
| 0000441002 | 4805 (222) | exact | exact | exact | 3 / 3 |
| 0110820000 | 3515 (224) | 3451 (156: claw 228 takes the thrown P-switch, the game does not) | 3451 (228) | exact | 1 / 3 |

**Stage (c)** (first 5,000 inputs of enum5, hit.h decisions): **no give-ups; the deaths match exactly in 1,274
(25.5%)**, the count in 2,229 (44.6%). (Last round 20.1%; with the ride and upd fixes but not the let-go one, 18.6%.)

## What a trial is [C]

- `trial_init(T, mask)`: springs for tile x 4..22 in bits 0..18, P-switches in bits 19..37. All 38 items exist
  in their ?-blocks from 2197 with fixed serials (spring tx -> 108 + 2 (tx - 4), tx 22 -> 143; P-switch tx -> 146 +
  2 (22 - tx), tx 4 -> 181; seen, identical in all six trials); only the chosen ones are modelled (the others stay
  in their blocks and meet nothing). A chosen item starts from `item_drop_init` at the end of 2200, with the facing
  rule of item.md (`ch_item_dir`).
- Loads (each from its part's start state on its load update, running from the next): Bob-ombs 221..225 on 2258
  (`chamber_init.h`, filled from `bobw_trace/0000000000` as bob_check fills its model), claw 228 with its spring 229
  on 2266, claw 237 with spring 238 on 2278 (`claw_init`; the springs from `itemwB_trace/0000000000`), carriers 258 on
  2310 and 260 on 2314 (`carrier_init`). `chamber_init.h` is checked against the structs' sizes at compile time;
  regenerate it when bob.h's or item.h's structs change (command in `chamber_initgen.c`).
- The track P-switch (251) is not modelled as an actor: it is pressed on 4930 in every trial (crush.md), and on 4931
  the Bob-ombs are tested before their collision (`cr_hit` with the coins left, newest first, `cr_blast` after each
  death; crush.md). Then the trial is over: `trial_result` = `cr_result(coins, dead, gave_up)`.

## One frame [G] (claw.md / item.md "Update order")

1. Pass 1: claws 237, 228 (`claw_update` with a ClawItem view of what they hold or have as candidate; took / let go /
   put go to bob.h or item.h).
2. Note-block bounce actors (`bob_blocks_frame`, profile 36, so after the claws): releases then launches of Bob-ombs
   (rider bits 0..4) and items (bits 5..31: items 0..26). Seen: cls40 0020020004, claw 237 lets go of spring 229 on
   2,808 because the spring still shows +0x658 bit 3 (on a note block) when the claw looks; the launch comes after.
3. Items and carriers in ascending y at the start of the frame (base order springs, P-switches, carriers, newest
   first; stable): a carrier steps its track and its "do not throw" list; an item: the spring's rider search
   (hit.h `hit_spring_rider`) and press machine, `item_step_pre` + `item_collide` with the other actors' shapes,
   the spring's throw, the P-switch box's registration (`box_mode == 0`, item.md).
4. (The carriers' "do not throw" lists: a spring whose feet meet a carrier's top enters it in the spring's own
   update, right after its collision; the carrier counts the timers down in its update. Bob-ombs and P-switches
   never enter it. hit.md.)
5. Bob-ombs 225 .. 221: `bob_step_pre`, (4931: the crush), the collision, `solid_squash` -> death.
6. Pass 2: `claw_post`; its put moves the held thing (`bob_ev_claw_place_after` for a Bob-omb).
7. The hit phase: `ch_hit_decide` (hit.h: carrier throws, P-switch bounces off Bob-ombs (one per P-switch; the
   enemy's +0x2e0 kept in `bob_t2e0`, counted down in its update), spring-spring push, Bob-omb touch (a thrown one
   with the facing its throw gave it), claw candidates with line of sight, explosions knocking out Bob-ombs) or, in `trial_step_hit`, decisions given by the caller
   (`ChHit`; chamber_check -dumphit reads them from the dump).
8. Every item's place and press at the end of the frame become its shapes' "before" and its +0x304 for the next
   frame. **A held item's shape is at the claw's first place while the others meet it, and its "before" is where
   the claw's second half left it** (seen: this is what made Bob-ombs riding claw-held springs exact).

## Shapes [G] (solid.md)

Built for each actor's update from the others' current state: each item's top (spring: offset -press, before
-press at the end of the last frame), each P-switch's box while registered (box and the box at its previous
registration), each carrier's top and two sides. Crusher bits: P-switch box 15, carrier sides 3.

## Decisions made [C]

- **Lava bubbles and frozen coins: not modelled.** Dumped (`runs/bobbub_trace/0000000000`, profile 185): nine
  bubbles appear between 2262 and 2302 in columns 3, 4, 5 (two), 7, 9, 18, 19, 23 and fall straight through the
  chamber (6 px a update when fast), melting the frozen coins of their column on the way (the bubble over (5, 96)
  waits there until about 2290). An item cannot reach a coin row before its column's bubble has passed: items start
  at y 1954..1986 at 2200 and fall at most 4 px a update (reaching row 96 at about 2325, row 88 at about 2340), and
  every bubble is below and faster. Bob-ombs land at about 2700, carriers start at 2310 on the bottom-left corner
  (a bubble passes x 88 near y 1368 at 2316; the carriers' track model is exact through it in all trials). So every
  frozen coin has melted before anything modelled can meet it, and the bubbles meet nothing modelled. (Same in
  every trial: the bubbles do not depend on the input.)
- **A dead Bob-omb's explosion [G, seen]** (dumps `runs/bobsq*_trace`, `runs/blastreach*_trace`, the counter read
  in `runs/blastcount1`): from its death update on, for 16 hit phases (D .. D + 15; hit.md "The lifetime"; it stays in state 4 at its death place unless its claw moves it), its
  collider +0x1748 is a box of half 18 x 18 at (0, 8), mask 0x10200cf: of the chamber's colliders it meets only
  Bob-ombs (hit.h `hit_box_blast`, `hit_bob_blast`). A Bob-omb it meets in a hit phase is **knocked out**: state 4,
  +0x520 bit 10, vy 3.9, its collider disabled, it flies off and is gone about 90 updates later. It does **not**
  call the death function, is **not counted** (the clear-condition counter stayed at 6 with two knocked out in
  0004000001) and does **not explode** (no collider of its own, so no coins). Checked: every knock-out in 31
  game inputs with an early death is predicted by the box rule, on the update it happened (offsets up to (-25.4,
  23.6) four updates after the death), and the Bob-ombs at (17.2, 36.1) and (15.0, -35.5) were not touched. The
  model: `bob_on = 3` (out of play), in the hit phase. The explosion does not touch items. The crush pass on 4,931
  is unchanged (crush.md: the trial ends there).
- Item let-go by a claw: item.h's `item_ev_claw_release` / `item_held_exec`.

## Gave-up flags (Trial.gave; bit 16 of the result)

| Flag | When |
|---|---|
| 1 PART | a part's gap flag (bob.gap, item.gap: a state or sub-state without a rule, a note block in a phase without one) |
| 2 CLAW | claw.h's CLAW_EV_REFUSE (the player rule) |
| 4 RIDERBIT | an item beyond the 27th on a note block |
| 8 BLAST | (no longer used: explosions are modelled) |
| 64 CEIL | (reserved: a spring's throw under a low ceiling, vy 2.75) |
| 128 COIN | (off: CH_COIN_GIVEUP, the old refusal of coin trials) |
| 256 COINEV | more than 15 loose coins in one trial (never seen) |

## Stage scripts

- (a)/(b): `chamber_check [-dumphit] <names>`; `CHDBG=<serial> CHFROM=<update>` for a trace.
- (c): `python3 -I levels/3V8-C74-BMF/sim/chamber_batch.py [N] | extracted/levels/3V8-C74-BMF/simwork/chamber/chamber_batch [-q]`
  (build line in chamber_batch.c).

## Wanted from the parts

- **(mach3) solid.h, "shapes of an actor that stands on me" when that actor is pressed against the ceiling**
  (0070128430 P-switch 180 at 2,720, 0420788901 P-switch 162 at 3,160): P-switch 160 / 178 stands on the rising
  P-switch with its own head on the one-way ceiling (+0x658 0x3000103, box registered, +0x2e0 = 6); the game's rising
  P-switch's head stops at the rider's box bottom (y 1,548 = 1,558 - 10), the model's passes it because chamber.h's
  `owner_on` (= the rider's on_id) says the rider stands on it (main+0xe207b0). So the contact-owner slot coll+0x358 does
  not name the feet owner when the head also hit (or holds something else then); not read.

- **(mach3) solid.h, a spring wedged between the wall and a rising P-switch box gets no head hit** (0022780901 spring
  229 at 3,493, x 56, P-switch 178's box at x 57.4..73.4 rising 1.2 with 178 on thrown 176; 1300210820 spring 118 at
  3,319 beside P-switch 154 on thrown 156): the game's spring stays at its y with +0x658 0x1007103 (head), the
  model's query gives 0x3005. With the head, chamber.h's stack bump already does the rest (the thrown P-switch's vy 0).

- **solid.h / item.h**: a spring's feet sensor refuses the margin on another spring's top (core+0x3b8 = 0x86000000,
  bit 31; a P-switch's and a Bob-omb's are 0x6000000). solid.h has `solid_query_f(..., SOLID_NOMARGIN_SPRING)`;
  item.h should call it for springs.
- **item.h**: which ride step an item takes from a moving top. bob.h uses the segment end on the rider's side
  (`solid_top_dx_at`); for items that rule fixes 0110820000 2,866 (item 164 on P-switch 156) but breaks 0000000001
  2,366 (item 108), so chamber.h keeps item.h's `solid_top_dx`. The game's rule is not found.
- **bob.h, the ride on a moving top, ulps** (stage a, the first difference in three of six trials; the same values
  the game gets through another rounding): 0000080000 Bob-omb 225 at 4,578 on a thrown P-switch; 0000441002 222 at
  2,816 on a thrown spring; 0000000000 225 at 3,120 on spring 229 held by claw 228 (x exact, y differs).
- (Settled 2026-11-16 by solid_top_ride; kept for the record) **bob.h / solid.h, the first leave in the commonest input** (stage c: 0000000000, no blocks, game 2 deaths, model 1;
  dumped in `runs/itemw_trace`): Bob-omb 225 stands on spring 229 while claw 228 carries it (spring state 16, press
  4). Exact through 3,119; on 3,120 the game's x is 251.040268, the model's 251.040253 (1 ulp: the spring moved
  248.238571 -> 248.658951 in the claw's first half, the model adds 0.420349, the game 0.420364), y and everything
  else exact. The ride on a claw-held top must be summed in another order or from other values (e.g. the claw's
  hand position, or the shape's own float step) than `x + (now - before)`. The same kind of 1-ulp ride difference
  is the first difference of 0000080000 (225, 4,578) and 0000441002 (222, 2,816). In a chaotic chamber these ulps
  become a different run within a few hundred updates; this is now the main cause of stage (c) mismatches.
- **claw.h / hit.h, the claw's candidate** (0110820000 at 3,450-3,451): claw 228 takes P-switch 156 while it
  flies thrown by a carrier (state 12, vx -1.75, f524 8); the game does not. Which condition of the claw's take test
  refuses a thrown item is not known (claw.md "Can it be taken"); it is the first leave of this trial.
- **hit.h, the Bob-omb touch** (1001000041 at 3,963-3,964): the game sets +0x528 bit 27 on 222 from 3,964, hit_bob_bob
  says no; not looked at yet.
- **solid.h / item.h, a head against a P-switch box that rides on the mover** (0110820000 at 4,375; the first leave
  of that trial now): spring 238 launches P-switch 156 (vy 5.5), which carries P-switch 164 on its top (164's box
  registered, at 1,438..1,454 from its last update). In the model 156's head (1,422 + 16 = 1,438 before, 1,444 after)
  meets 164's box bottom and stops (vy 0, +0x658 0x3000000); in the game 156 moves the full 6.8125 (y 1,428.8125, vy
  5.3125) and 164 follows. A head that starts exactly at a box's bottom does not hit it here (or a mover does not hit
  the box of what rides on it).
- **solid.h / item.h, the opposite case** (0110820000 at 4,431, with the earlier model): P-switch 156 rising under
  P-switch 164 (both rising) ends exactly at 164's box bottom (head 1,542.5625 = bottom) and the game stops it (vy
  0); the model passes. Both cases are the head-against-moving-box test.
- **item.h, a P-switch carrying a spring into a ceiling** (cls40 0010000202 and 0010400008 at 2,209, just after the
  drop: a spring and a P-switch hit in the same column): P-switch 164 / 176 rises with the spring on its top; on 2,209
  the spring's head meets the ceiling (+0x658 0x1000000) and the game's P-switch stops (vy 0 at y 1,971.5), the
  model's keeps vy 1.125.
- **solid.h, the sideways jump on the note-block row** (cls40: 0010000180 Bob-omb 224 at 2,951, 0000082020 224 at
  3,689, 1000000014 224 at 3,934, 0000084080 221 at 3,501): a Bob-omb standing or landing on row 83 (y 1,344, on a
  note block, +0x658 0xb) is moved 4 to 8.5 px sideways in one update by the model (+0x658 gains 0x1000 or 0x2000, a
  side contact); the game's moves only by vx. The commonest single kind left that is the parts'.
- **bob.h / item.h / blocks, note-block contact while sliding** (cls40: 0080010001 spring 229 at 3,366..3,368,
  2000000104 Bob-omb 221 at 3,986..3,988, 0140000020 224 at 3,334..3,336: thrown (state 12), sliding on row 83, the
  game keeps +0x658 0xb and +0x524 0x100000 and the block launches it (vy 5.5 / 5.7); the model has +0x658 1 or 0 and
  no launch. And the other way: 0202000008 222 at 2,935, 0110000020 222 at 3,562: the model launches, the game does
  not. 0041000002 223 at 3,338: lands on row 83 in the game (vy 0, +0x658 1), not in the model.)
- **item.h, a P-switch carrying a spring into the ceiling after the drop**: five of the 34 (list above); the details
  are the 2,209 entry further up.
- (settled in chamber.h, CH_HELD_BOX; item.h's box_mode could say it) **item.h, a P-switch held by a claw keeps its box** (cls40 0100000028 and 0100000808 at 3,094): P-switch 156 held
  by claw 237 (state 16) at y 1,417.16; Bob-omb 224 rising under it stops with its head at 156's y (vy 0, +0x658
  0x3000000), so the game's held P-switch has its box registered; the model's has box_mode 1 (off) while held.
- **item.h, a thrown item lands on a claw-held P-switch's top and pops up** (cls3d 0004300400 and 2000222001: spring
  229 thrown (state 12, vx 1.5) lands on P-switch 178's top at 2,391 while claw 228 holds 178 (state 16); on 2,392 the
  game's 229 leaves with vy 2.0 (1.8125 after gravity), +0x658 0, no +0x688; the model's stays on the top. Also cls3d
  0048012001 (item 166 at 3,435) and cls40 0004200002 (229 at 2,392): four of 70 sampled mismatches.
- **hit.h or solid.h, a rising item stopped (vy -> 0, nothing else) under another item**: 0110820000 156 at 4,431,
  cls40 0000000844 112 at 3,919, 2040000020 160 at 3,912 (under spring 229 at 1,555.5, 14.3 px above), cls3d
  2000400c01 229 at 2,565, 0800003003 150 at 3,565. No +0x658 ceiling flag in the game. The two item colliders do not
  overlap in the cases measured, so it is probably not the hit pass; still open (mine to find unless it is solid's).
- **solid.h / item.h, an item against the right chamber wall** (00a8013010 P-switch 162 at 3,238..3,240: at x 375.5 ..
  376 the game's has +0x658 0x5000 then 0x7000 and stays at 376.0; the model's has 0x1000 and moves to 377.49).
- **item.h, a thrown item's landing (state 12)** (cls610: 24408b0010 P-switch 181 at 2,439, x 118.5 / 123.89, vy 2.025
  / 0 (the game lands, the model bounces); 0020a05180 spring 122 at 3,093, vy 1.8375 / 0; 000a288830 spring 238 at
  3,195, y 0.5 px; 0012208026 238 at 3,477, y 3.5 px).
- **items at rest a few px off** (cls610: 0052228006 229 at 2,867, 1080117803 130 at 3,322 x 0.54, 0542084290 229 at
  3,346 y 2.0, 14a0401228 126 at 3,574 x 0.7, 0020380b01 124 at 3,079 x 0.11).
- **bob.h, Bob-omb singles** (cls610: 001220c010 223 at 2,517 x 285.14 / 280 (5 px); 0012238006 225 at 2,523 y 2 px;
  002600cc80 224 at 2,771 y 1 px; 0d40000600 223 at 2,914 x 1.5 px at y 1,552.1; 0220204030 222 at 3,192 y 2.5 px;
  2041030800 224 at 4,300).
- (**Settled in the coin round**: the coin is modelled, see "Where it stands (coin round)".) **(hit2, 2026-11-15) A new actor: the loose coin, profile 75.** An explosion before the switch that takes a coin
  (crush.md's reach) leaves a profile-75 actor at the coin's tile (002a01110f: serial 506 from 3,949 at (9.5, 96),
  falls at vy -6.34, rides spring 229 from 4,042 and starts its press one update before the model; 2028400828: serial
  434 at (5.5, 90), gone after 2 updates). It is the first lasting difference of 002a01110f. Its update, shapes and
  how it rides are not read (its profile's vtable, from `LOCK_LIVE_OUT`'s log). `CH_GU_COIN` (chamber.h, off by
  default) refuses such trials: on the 3+ set it refuses 696 of 3,000 (only 47% of them exact, against 66.8% of the
  rest), so the coin matters; modelling it is the fix, refusing costs a quarter of the search's trials.
- **(hit2) 2028400828 at 3,131**: claw 237 holds spring 118 (Bob-omb 222 riding it, 223 rising under it). claw_check
  and item_check are both exact one-step on this dump (`runs/collsq_trace`), so the parts are right given the other's
  values; the assembled frame is not: the game's held spring ends its update at 251.0366 (= the hand after the
  claw's second half), the model's at 250.2173, and both are at 249.3519 the next update. Something the chamber feeds
  the held spring's update (or the claw's first place) at 3,131 differs from the dump; not found.
- **(mach2, 2026-11-15) solid.h, the recorded feet hit point of a mover pushed up onto a rising top** (item.md "A held
  item set down on a rising spring rides half the step"): cls610 0400510901 spring 108 (held by claw 228) on spring 130
  at 3,010 and cls3d 0000400251 spring 229 on spring 126 at 3,899: the game's ride the frame after the landing is
  exactly half the top's step (main+0xe2c870's dy = top now - H.y, so H.y lies halfway along that frame's rise); the
  model's H (`SolidHit.gy`, the mover's final y) gives the full step. Both are the first leave of their trial.
- **(mach2) bob.h / blocks, a set-off at a = 14 by a sliding Bob-omb** (cls3d 0004300400 Bob-omb 223, state 12, on
  tile 6 whose bounce actor an item made at 3,460): 223 lands at 3,472 (a = 12), hops (SideBound's bounce), lands again
  at 3,474 (a = 14). Model: registered and held, then launched by the set-off pass at once (vy 5.7). Game: +0x658 = 1 at
  3,474 and 3,475 (never 0xb: not held), launched at 3,476 (vy 5.7, state 0). Read: main+0x1396470 (the touch's
  register) runs before the bound request main+0x138d6b0 (order found with a reading
  aid); it holds (vtable +0x1f0) only when the rider was not in the block's last-frame ring. Why the game
  neither holds nor launches at 3,474 is not found.
- **(mach2) bob.h, the feet link for Bob-ombs**: chamber.h keeps it in `Trial.bob_link` / `bob_qy` (item.h
  `item_feet_link`); bob_check still rides unconditionally (fine on its dumps, but a Bob-omb resting without vertical
  move or push would not ride in the game).
- **(mach2) solid.h, the coin blocks after the switch** (only needed if the trial is run past 4,931, e.g. for the game
  deaths at 4,942 / 4,943): from 4,931 every coin tile still in the tile map is a solid tile of word 0x08100008 (kind
  8, attribute 0x100000), class B, 16 x 16 at its tile, in the static grid's cell order (chamber.md "The switch
  frame"). solid_static_gen.py drops them (kind 5); a flag word of present coins (crush.h's `T->coins`) and "P active"
  passed to the static casts would do it.
