# Stages 4 and 5: prove it in the game, then teach the player

## Stage 4: prove it

A candidate is a claim by the copy. Only the game can confirm it. The first candidate for N7Q-04Y-GSF killed 14 of the
15 it needed.

1. **Write it as a pad** from the start of the course: the route from `route.pad`, then the candidate's input, then the
   way to the goal. No warps and no edited course. Turn the input into button presses with a script and keep the script
   (`make_pad.py` in both finished levels is the example).
2. **Run it** with `recomp/run_course.sh` and screenshots at the moments that matter. It counts when you have *seen* the
   counter full and Mario through the goal, in the logs and in a picture.
3. **If it fails,** find the first update where the copy and the game differ. That is a mistake in the copy or in the
   check, and worth more than the candidate was. Fix it in stage 2, then rejudge the old candidates before searching
   on.

### Would it work for a person?

A pad is exact to a sixtieth of a second. Thumbs are not. Play variants in the game, not only in the copy, changing
one thing at a time and then several at once:

- each button press a little early and late, and jumps short and long,
- the same choices in another order,
- walking slower, stopping, waiting before a door or a pipe,
- the last steps late,
- the game's dice in another state (`LOCK_RNG_KICK`), if anything on the way there uses them.

Write down how much room there is at each step ("up to 2.7 seconds late still works"). With several wins, choose the
one with the most room, not the first one found. Of the three wins in 3V8-C74-BMF, the one to play was the one that
used no dice and worked in any order.

If the only win needs exact timing, look for a way to help before giving up on it: an input that can be held instead
of tapped, a wait that lines things up, a sound to press on. If there is none, record it as solved for a tool only,
say so to the player, and go on with the search if they want.

Update the Status block and commit the pad and the evidence. Now you may say that it works in the game. "Solved"
belongs to the player's own clear.

## Stage 5: teach it

If the level came with a `HAND_GUIDE.md` or a `solutions/` folder, start here: read it, check that it says how it was
confirmed, and walk the player through it.

Write `levels/<ID>/HAND_GUIDE.md`. `levels/3V8-C74-BMF/HAND_GUIDE.md` is the model (it lacks point 5). In this order:

1. **What to do,** as a picture or a table: which blocks, counted from a wall the player can see, in the direction
   they walk. Say what they must not touch. Make the picture with a script from the input itself, and check that its
   columns line up: a hand-drawn one here was off by one block.
2. **What does not matter** (order, speed, direction), so that they do not worry about it.
3. **What they should see, and when:** the timer and the counter at each step. This is how they notice a mistake early
   and restart, instead of playing on for minutes.
4. **The route** step by step, in game words, with the few moments that need care marked, and how much time they have.
5. **If it goes wrong:** the likely slips, and what each looks like.
6. **How it was checked,** in a line or two.

Then help them learn it:

- **Give the steps in the chat too,** short enough to read with a controller in hand.
- **A video helps most people.** `recomp/record_run.sh <pad> <out.mp4>` (with `TITLE_MOD` set) records the run in real
  time with sound. macOS will ask for Screen Recording permission. For captions and a button display see
  `levels/3V8-C74-BMF/guide_video/`; for a rhythm or cue track, `levels/N7Q-04Y-GSF/cue_video/`. The video shows the
  game, so it stays out of git, and it is the player's decision whether to share it. A guide in this repo may name a
  video that is not on this computer. Leave it out, or record it again from the pad once the lab is set up.

Then they play. Real play on a Switch has matched the runs here each time it was tried (three times). If it fails for
them, do not blame their thumbs first. Ask for three things: what the counter showed, at what timer reading, and
whether they noticed a slip. Compare that with the table in the guide. It nearly always points at the step.

When they clear it, congratulate them properly. If the course had no clears, it may be the first in the world. Then
set the Status block to "done" with the date and how it was cleared, update the "Levels" table in `AGENTS.md`, stop
anything still searching, offer to clean up what the search left on their computers, and commit.
