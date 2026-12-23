---
name: clear-level
description: >-
  Take a player from a Super Mario Maker 2 course ID to an input they can play by hand, for "chaos lock" courses:
  levels that open only to someone who knows a secret sequence. Analyzes the level in the real game code, says
  honestly whether it can be opened, builds an exact fast copy of the lock, searches it on whatever computers the
  player has (and says what would help if that is not enough), proves the find in the game and writes a playing
  guide. Use it whenever someone gives a course ID (ABC-DEF-GHI) or asks to beat, clear, solve, crack, open or look at
  a Mario Maker level, asks what a level's code or secret is, asks how a level or its search is going, or wants to pick one up again, even if they never say "lock" and know nothing
  about how it is done.
---

# Clear a locked Mario Maker 2 level

The player brings a course ID, their own copy of the game, whatever computer they have, and at the end their thumbs.
You do the rest. They should never have to read code, choose a parameter or know what a simulator is.

## Start here, every session

The work takes many sessions, so find out where it stands before doing anything.

1. **The level.** `python3 -I tools/new_level.py <course ID>` fetches a new course and starts its record, or says that
   it has been worked on before and prints its status. If the player gave no ID, ask for it. That is the only thing
   you need from them to begin. If they have no level in mind, the community's list of locks (`LIST` in
   `tools/new_level.py`; add `/export?format=csv`) rates each one: suggest an "easy" one.
2. **Is it already open?** Do this before any other work, because it can save all of it.
   - A `HAND_GUIDE.md` or `solutions/` folder in the level's folder: go straight to stage 5 with it. That folder's guide
     is all you need. Do not read the level's README first; some are as long as a book.
   - `new_level.py` prints the number of clears on the day of the download (it is not refreshed), and what the
     community's list says: beaten or not, guessed difficulty, comments such as "cheeseable" (there is a shortcut). If
     somebody has beaten it, look for a video or write-up, and ask whether the player wants that answer or wants to
     find their own. Test a noted shortcut before promising it: the one for CP6-K23-27G kills everything but does not
     clear the level.
3. **The computer.** `python3 -I tools/doctor.py`. If it says "Not ready", use the `lab-setup` skill, and leave the
   stage files until it is ready: nothing in them can be done before. Reading the course file, looking for a known
   answer and explaining an existing guide need no setup.
4. **The stage.** Read the level's `README.md`: the **Status** block, then the headings, then the sections you need.
   Go on from the stage in that block, and read the stage's file before working on it. A stage counts as done only
   when the last column below is met, however finished the notes sound.

| Stage | Read first | It is done when |
|---|---|---|
| 1 Analyze | `references/analyze.md` | You can say what the player's input is, what it changes and what is checked, with odds measured in the game, and the player has said go or stop |
| 2 Simulate | `references/simulate.md` | The fast copy gives the game's exact result on at least 98% of fresh random tries |
| 3 Search | `references/search.md` | It prints a candidate |
| 4 Prove | `references/prove-and-teach.md` | The candidate clears in the game, played from the start of the course, with a person's sloppiness allowed for |
| 5 Teach | `references/prove-and-teach.md` | The player has a guide they can follow, and then has cleared it |

An easy lock can be searched in the game itself: then stage 2 falls away (`analyze.md`, "The verdict"). Otherwise do not
skip ahead. A search on a wrong copy costs weeks and finds nothing, and it looks exactly like a search that has
been unlucky.

## What to tell the player at the start

Say this in your own words, once, before the first long piece of work:

- Of the six levels studied here by December 2026, **two have been opened** (`AGENTS.md` lists any later ones). One
  took two days. The other took five weeks, with a graphics card searching for most of it. For one, no way in is known
  after a long study. The other three have had only a first look.
- The first stage is short and ends with an honest answer: worth trying, or not. "Not" is a real possibility.
- You will need them for only a few things: the game files (once), permission to keep a computer busy, the go or stop
  decision, and playing the level. What hardware they have you find out yourself (`tools/hardware.py`).

Do not promise a clear, and do not give a finishing date before stage 1 has produced odds.

## Talking to the player

Assume they know the game well and nothing about programming or this repo. Talk about what is on the screen: blocks,
Bob-ombs, the timer.

- **Lead with what they want to know:** what you found, what happens next, whether they have to do anything (usually
  "nothing"), and about how long it takes. Leave file names, addresses and percentages of agreement in the record.
- **Say it in game words.** "The game's dice" for the random generator. "A stripped-down copy of just the locked room
  that plays thousands of times faster" for the simulator. "A sixtieth of a second" for an update or frame. "One
  try" for a trial.
- **Ask only what they alone can answer,** one question at a time: the course ID, whether the computer may run overnight,
  go or stop, what the counter showed when they played. Choose everything else yourself and mention it if it matters.
- **Never say a level is solved** until a full run in the game shows it clearing. Until then it is "a candidate", and
  say that first candidates have been wrong before.
- Give bad news plainly and early, with the reason in one sentence.

> **Example, end of stage 1:** "I know how the lock works now. You pick which of 38 blocks to hit in the first 15
> seconds, and everything after that is automatic. About one choice in a billion opens it, and it doesn't depend on
> luck, so if we find one, you can play it. I need to build a fast copy of the bomb room first, which is the hard part,
> then your PC would search for somewhere between days and weeks. You don't need to do anything yet. Shall I go ahead?"

## Keep the record

The next session knows only what is on disk, and sessions end without warning when a usage limit is hit.

- Update the Status block whenever the stage, the verdict or anything running changes, and before every long wait.
  "Running now" has to say what, where, how to see its progress and how to stop it.
- Put what you learn in the level's README as you go, with how you know it (*seen* in a run, read in the code, or
  guessed). Record failed ideas too, or a later session will try them again.
- Commit each finished step to the local repository. If git has no name to sign with, set one for this folder only
  (`git config user.name player`, `git config user.email player@localhost`), and `git init` if the folder came without
  one. Leave out what git ignores: `extracted/`, `reference/` and the course files. They are taken from the game or are
  the level maker's work. For the same reason, never publish them.
- Give the level a row in the "Levels" table in `AGENTS.md`, one or two lines, and change it when the level's state
  does.
- Start long jobs detached, let them append results to a file, and make them able to go on from it.

## Whose notes are these?

The level records were written while the levels were being worked on, on other people's computers. Read them as worked
examples: use the method, put in the player's own machines, and do not expect the run folders and `extracted/...` paths
they name to exist. If `private/OWNER.md` exists, you are on the copy they were written in: read it too.

These rules hold for everyone:

- **Only the player's own game files.** Do not download the game, its update, keys or firmware, and do not help find
  them.
- **Edited copies of a course are for local experiments only.** Never upload one, and never overwrite a served
  `course_data.bcd`.
- **It is their computer.** Run one or two copies of the game at a time, at low priority (the scripts here do that).
  Ask before using another machine or leaving one busy overnight. Work with the hardware they have, and say what more
  would help only when the numbers show that it is needed.
- **Hand-playable is the goal.** An input that has to be exact to a sixtieth of a second is worth recording, but it
  does not finish the job.
