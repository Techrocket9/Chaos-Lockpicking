# The player's game files

The lab runs the real game, so it needs the player's own copy of it. This repo has none of these files, does not handle
them, and cannot give them. Do not download them, search for them, or help the player find a download.

## Who does what

**smm2recomp takes the files in, not this repo.** It is the program that runs the game here, and its player release has a
setup screen for exactly this. The player does it once, on their own, with their own files. Afterwards this repo only
links to the folder that came out of it:

1. The player gets smm2recomp from its own page (https://github.com/smm2recomp/smm2recomp, "Releases") and starts it.
   Ask before you download it for them.
2. Its setup screen asks for their game (Super Mario Maker 2 **with the 3.0.3 update**, the last one) and what goes with
   it, and explains what it wants. Its README has the details. Let them choose the files there themselves. You need not see
   them, and should not ask to.
3. They start the game once, and it reaches the title screen.
4. `bash tools/setup_lab.sh game` finds the folder, checks that it is version 3.0.3 and complete, and links it. If the
   folder is in an unusual place: `--from <folder>`. The usual ones:

| System | Folder |
|---|---|
| macOS | `~/Library/Application Support/org.smcraft.smm2recomp` |
| Linux | `~/.local/share/smm2recomp` |
| Windows | the folder that `smm2recomp.exe` is in (for WSL2, copy its `extracted`, `fonts` and `sysdata` folders into a folder inside WSL, and pass that with `--from`) |

Not tried from this repo yet: the released program's own setup. What has been tried is the `game` step, on a folder of
the same shape that was laid out from source (2026-12-21).

## Asking for them

Ask first of all, in words like these: "To test things I have to run the real game on this computer, from your own copy
of it. Some people already play their Switch games on a computer. Do you? If that means nothing to you, the answer is no,
and that's fine."

If no, whether and how they get their own game onto a computer is their decision and theirs to work out. The rules for it
differ from country to country, in some it is not allowed even for a game they own, and changing a console can break it
or get it banned from online play. Say that once, plainly, and do not walk them through it.

### If they have only a normal Switch

This is the most likely answer. Then the lab cannot run here, and no new level can be opened. Say so kindly, and offer
what is left:

- If somebody has already cleared their level, help them find and follow that way.
- The levels opened here come with a guide that can be played on any Switch (3V8-C74-BMF, N7Q-04Y-GSF).
- Explain how their level works, as far as the notes show it. (Opening a course file also needs the game files.)
- If they know somebody whose lab runs, that person can do the work and send them the guide.
- Their computer can still help somebody else's search (`tools/pack_search.py`).

Set the level's Status to its stage with "waiting for game files", not to "stopped": the level itself may be fine.

## Care

- What the `game` step links to stays on this computer. `reference/` and `extracted/` are ignored by git for that reason.
  Never commit, upload or quote anything from them, and never put a key in a chat, a log or a file here.
- The originals are only read.
