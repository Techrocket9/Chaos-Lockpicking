# 3V8-C74-BMF by hand: how to clear it

**State on 2026-12-20: solved.** The eleven blocks below open the lock. The GPU search found the choice on
2026-12-19 (input `23c0120065`). On 2026-12-20 it cleared in smm2recomp in full played runs from the course start
to the goal: once on the plain route, and once with the blocks hit in a scrambled order and both late pipes entered
late. **It was then cleared by hand on a real Switch** with this guide.

**Video:** `extracted/levels/3V8-C74-BMF/video/guide_23c0120065.mp4` (git-ignored; 2:10, real time with game sound).
It shows the whole clear with captions, a diagram of the blocks that turn green as they are hit, and the controller
input at each moment. "Video" below gives the commands that rebuild it.

The whole course is a ride. Your real job is to hit the right eleven ?-blocks in the first 15 seconds. After that
there are two pipes to walk into and the goal room.

## The blocks

    Upper row (springs): 1st corridor, walking right
      1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19
      X  .  X  .  .  X  X  .  .  .  .  .  .  .  .  .  .  X  .

    Lower row (P-switches): 2nd corridor, walking left
      1  2  3  4  5  6  7  8  9 10 11 12 13 14 15 16 17 18 19
      .  X  .  .  .  .  .  .  .  .  .  X  X  X  X  .  .  .  X

- **Upper row: blocks 1, 3, 6, 7 and 18.**
- **Lower row: blocks 2, 12, 13, 14, 15 and 19.** Walking left you meet them as 19, then 15, 14, 13, 12, then 2.
- Count each row from its left end, 1 to 19. The first corridor's left end and the second corridor's right end have
  walls to count from. In the course data the blocks are tiles x = block + 3 (springs on tiles 4, 6, 9, 10, 21;
  P-switches on tiles 5, 15, 16, 17, 18, 22).

**Nothing in this run is random.** No explosion sets a coin loose, so the game's random generator never touches the
outcome. That means:

- **The order does not matter.** The simulator gives the same win for every one of 2,000 random hit orders out of
  the 86,400 possible ones. In the game, both the plain order and a scrambled one clear.
- **Your pace does not matter.** Walk or stop, take as long as you like, as long as you are in place in time
  (step 4).
- Which way each item faces when it pops out does not matter either (all 1,024 combinations win in the simulator).

What does matter is the set of blocks. **Hit each of the eleven once and no other block.** A second hit on a block
already used does nothing. A wrong block cannot be undone, so restart.

## What you should see

The timer readings come from the recorded run. A second either way is normal.

| Moment | Timer | Counter |
|---|---|---|
| Start | 500 | 0/24 |
| The fall: the big Bob-ombs explode and Mario drops into the cell | about 465 | 5/24 |
| P-switch music; the floor under Mario drops one tile | 420 | 10/24 |
| Mario comes back out of the green pipe | 419 | 12/24 |
| The lit Bob-ombs explode, about 4 s later | 415 | **24/24** |
| Walk through the gate | about 406 | 24/24, course clear |

The timer stands still while Mario rides through the green pipe and back (about 6 seconds).

## Route

1. **Start.** Walk right onto the blue pipe and press DOWN.
2. **First corridor (between the two rows of ?-blocks).** Walk right. Jump once under blocks **1, 3, 6, 7 and 18**
   of the row *above* you. The corridor is one tile high, so a jump is only a bump. Each spring pops out on top of
   its block and stays there.
3. **Second corridor.** At the right end you drop into the corridor below. Walk left. The row above you now is the
   row you walked on before. Jump once under blocks **19, 15, 14, 13, 12 and 2**. Each P-switch pops out on top.
4. **The coin.** Keep walking left to the wall. Mario ends up standing in the coin at the far left, on a red block.
   Be there before the timer reads about 466. The plain walk gets there at about 487, so there is plenty of time.
   Then touch nothing.
5. **The fall (timer about 465).** The big Bob-ombs explode above you, the red block vanishes, and Mario falls a long
   way into a one-tile cell beside the chamber. The counter reads 5.
6. **Wait about 44 seconds.** Touch nothing. The chamber does its work.
7. **Timer 420: hold RIGHT at once.** The P-switch music starts and the floor under Mario drops one tile. The counter
   jumps to 10. Hold RIGHT and Mario walks into the green pipe. He rides out through a side room and comes back out
   on his own (no input), then drops to the bottom of the column in front of a blue pipe. The counter reads 12. There
   are a few seconds of slack: entering the green pipe 2.7 s late still clears (checked in the game).
8. **Wait for 24.** The lit Bob-ombs that have just appeared explode about 4 seconds after you come back. The counter
   reaches **24/24** and the gate is open.
9. **Hold RIGHT into the blue pipe right away**, before the P-switch music ends. The floor you stand on lasts only as
   long as the P-switch. If Mario drops one more tile you were too late and cannot enter the pipe.
10. **Goal room.** Mario comes out of a pipe high on the right and is thrown left across the room. **Let go of the
    stick** (holding RIGHT drops him in the pit). He lands on the floor on the left and slides to the wall.
11. **The pit.** Between you and the gate is a pit three tiles wide. Over the last three tiles of floor before it are
    three hidden blocks, one tile above Mario's head. You cannot jump the pit from the floor: any jump there hits a
    hidden block.
    - Walk right until you are under them (the floor's last three tiles) and jump under each, so all three appear.
      Go slowly near the edge: Mario takes more than a tile to stop or turn round from a walk.
    - Walk back left until you are clear of the blocks, then jump up onto them.
    - Walk to their right end and jump the remaining two tiles to the ground the gate stands on. Don't overshoot:
      a spike trap hangs on the gate's far post, two tiles up.
12. **Walk right through the gate.** The clock stops and the course is clear.

## Hitting the right blocks

- A jump hits the block above Mario's head. If he is standing across the line between two blocks, it hits both.
  In tests, standing within about 3 px of a block's centre always hit that block alone, and standing within about
  2 px of the line between two blocks hit both. In between, it depends on which way he is moving.
- Take the most care next to the blocks you must not hit. In the upper row those are 2 (between 1 and 3), 4 and 5
  (between 3 and 6), 8 (after 7), and 17 and 19 (on either side of 18). In the lower row they are 1 and 3 (on either
  side of 2), 11 and 16 (on either side of the run 12 to 15), and 18 (before 19).
- Neighbours that are both wanted (6 and 7; any two of 12 to 15) can be hit with one jump on the line between them.

## What has been checked

- **In the game (smm2recomp, title-screen play, full runs from the start to the goal), 2026-12-20:**
  - Plain route (`simwork/win/win_23c0120065.pad`: make_pad.py's walk-through order, green pipe at update 4,940,
    blue pipe at 5,560, then `ending.pad`'s goal room). Run `win_23c0120065_full`: five Bob-ombs crushed at the flip,
    the counter at 5, 10, 12 and 24, the gate passed and the course cleared. The video is a second, real-time
    recording of the same pad, and it clears the same way.
  - Scrambled order, late pipes. The upper row was hit in the order 3, 1, 7, 6, 18 and the lower row 19, 13, 12, 15,
    14, 2 (Mario walks back and forth). The green pipe was entered 160 updates (2.7 s) late and the blue pipe 140
    updates (2.3 s) later than on the plain route. Runs `v1_23c0120065_full` and `v1b_23c0120065_full`; the second
    logged the items and `check_pad_order.py` confirmed the order. Same deaths, shifted by the later pipe; 24/24 and
    a clear.
- **In the simulator:** the same win for 2,000 random hit orders and for all 1,024 item facings. No early explosion
  reaches a coin, so there is no random draw.
- **On the Switch, by hand: cleared on 2026-12-20** (Course World play).

## The other wins found (2026-12-18/19)

- **`198181440c`**: upper row blocks 3, 4, 11, 15, 17; lower row blocks 5, 6, 13, 14, 17, 18. It cleared in the game
  on the plain walk-through (run `win_198181440c_full`), but it is harder by hand for two reasons. Only about one
  hit order in eleven wins (184 of 2,000 in the simulator), so you would have to keep to the walk-through order. And
  an early explosion sets a coin loose, which brings in the random generator. The result was the same at all 4 later
  generator states tried.
- **`225882a030`**: needs one exact state of the random generator (a different result at all 4 later states tried),
  and on the plain route only four Bob-ombs are counted at the flip (the fifth would die only if Mario waited in the
  cell). Not playable by hand.

## Before the win

The best before 2026-12-18 was 23 of 24. One such choice was played on a real Switch on 2026-11-16:
upper row blocks 4, 8, 9, 11, 17 and lower row blocks 1, 7, 8, 13. The 167 distinct 23-of-24 choices found by then
are in the README and the montage.

## Video

The winning pad is also in git as `solutions/win_23c0120065.pad`, so a fresh copy of the repo can replay it.

```bash
TITLE_MOD=$PWD/extracted/levels/3V8-C74-BMF/title_mod sh recomp/record_run.sh \
    extracted/levels/3V8-C74-BMF/simwork/win/win_23c0120065.pad extracted/levels/3V8-C74-BMF/video/win_23c0120065_raw.mp4
python3 -I levels/3V8-C74-BMF/guide_video/make_guide_video.py \
    extracted/levels/3V8-C74-BMF/video/win_23c0120065_raw.mp4 extracted/levels/3V8-C74-BMF/video/guide_23c0120065.mp4
```

The pad itself is `make_pad.build([4, 6, 9, 10, 21], [5, 15, 16, 17, 18, 22], pipe_b=4940, pipe_c=5560, end=5800)`
followed by `ending.pad` from position 5,560 on, plus 600 idle updates. The caption script's header explains how
its times are tied to the recording.
