---
name: lab-setup
description: >-
  Get a computer ready to work on Super Mario Maker 2 levels with this repo: the Python tools, the program that runs
  the real game with measuring hooks (smm2recomp), the player's own game files, and the code-reading tools. Use it
  when tools/doctor.py says "Not ready" and the game has to be run, on a new computer, when a course will not run or
  the game build is missing or broken, or when someone asks how to install, set up or get started with this repo,
  whether their computer is good enough, or what files they need, even if they do not mention a level.
---

# Set up the lab

The person may never have used a terminal. Run everything yourself, and ask them only for what is theirs: their game
files, their password when macOS asks for it, and leave to install things.

## The loop

```bash
python3 -I tools/doctor.py
```

It only reads. It lists what is there and what is missing, with the fix for each.

**Have the game files conversation first** (`references/game-files.md`), before you install anything. It is the one
thing you cannot do for them, it may take them a day, and without it the rest is useless.

Then do the first missing item, run the check again, and go on until it says "Ready to run a course in the game". Every
step below can be repeated safely. If `python3` or `git` is missing: on a Mac `xcode-select --install` supplies both, on
Linux the package manager does.

| Step | Command | Time | What the person does |
|---|---|---|---|
| Mac: Apple's compiler | `xcode-select --install` | 10 min | Click Install in the window |
| Mac: Homebrew, then packages | `brew install sdl3 ffmpeg` | 5 min | Homebrew's installer (brew.sh) needs their password: let them run it |
| Linux: compiler and packages | the `apt install` line that `doctor.py` prints | 5 min | Types their password |
| Python packages | `bash tools/setup_lab.sh python` | seconds | |
| Game runner source | `bash tools/setup_lab.sh recomp` | under a minute | |
| Game files | `bash tools/setup_lab.sh game` | seconds | Sets up their game in smm2recomp first: `references/game-files.md` |
| Build | `bash tools/setup_lab.sh build` | 16 min measured with `JOBS=8` before `bash`; allow twice that without | |
| Code reading | Ghidra (Mac: `brew install ghidra`; else ghidra-sre.org), then `bash tools/setup_lab.sh image` | a few min | Only needed from the simulator stage on |

Before the first install, say in one message what will be installed and why, and get a yes for all of it. `recomp`
downloads the game runner's source from GitHub at one fixed version, which the hooks here are written for. Do not
update it. Run `build` in the background: it is long and quiet, and its log is `extracted/setup_logs/build.log`.

## What it needs

Two different jobs, and they may run on two different computers.

**Running the real game** (stages 1, 2 and 4):

| Computer | State |
|---|---|
| Apple-silicon Mac | Tested. Everything here was made on one |
| Intel Mac, or a PC with Linux | Should work: the game runner supports them and the scripts allow for them. **Never tried.** They run other code paths, so do the comparison below before trusting any result, and say that you are the first |
| Windows PC | Only inside WSL2 (Linux inside Windows, installed with `wsl --install`), and never tried. Then it counts as Linux |
| Chromebook, tablet, phone | No. Offer what needs no lab: a known answer, an existing guide, an explanation of the lock |

**Searching** (stage 3): any Windows, Mac or Linux computer with Python, and any make of graphics card. `python3 -I
tools/hardware.py` says what is there and how fast it is. Not needed until much later: do not send anyone shopping now.

- About **15 GB** of free disk space for the setup and the first runs. Long studies fill more with run logs.

## Check that it works

Use any course that is already in the repo, so that a problem is a problem with the setup and not with a new level:

```bash
python3 -I tools/new_level.py LGN-544-TLF
printf '300 -\n' > extracted/setup_logs/idle.pad
TITLE_MOD=$PWD/extracted/levels/LGN-544-TLF/title_mod LOCK_HIDE_TITLE=1 \
  sh recomp/run_course.sh extracted/levels/LGN-544-TLF/runs/setup_check extracted/setup_logs/idle.pad 120
.venv/bin/python -I tools/read_trace.py extracted/levels/LGN-544-TLF/runs/setup_check/trace.bin 60
```

It takes half a minute to a minute, in a hidden window. Look at `recomp_frame_120.png` in the run folder yourself: it
should show Mario standing in the course. Show it to the person. It is the first thing they can see for their trouble.

**On anything but an Apple-silicon Mac, compare with a recorded result** before believing a run. Any level with a proven
input will do. N7Q-04Y-GSF's `solutions/README.md` gives the pad file, the course to load and what the game has to show:
the counter at 15/15 and the door open. A single different bit anywhere in the run gives another number. If it does not
match, this computer can still search, but not analyze or prove.

Then go back to what they came for. If they gave a course ID, continue with the `clear-level` skill.

## When something fails

- Read the end of the log that the message names. Fix the cause and repeat the step. Do not work around a check, such as
  the one for the exact game version: the addresses in the hooks fit only that version.
- **The `game` step finds nothing, or says the folder is not finished:** smm2recomp's own setup has not run to its end.
  See `references/game-files.md`.
- **The build stops with a compiler error:** a newer system or compiler may reject something in the game runner. Look for a
  small fix, note it in `AGENTS.md` under "smm2recomp", and do not move to a newer version of the runner.
- **The course is a blank SMB1 field:** the game did not accept the course file. Try the level above. If that one works,
  the setup is fine.
- **Only the picture is missing** (the trace is fine): the run was too short for the screenshot's update number.
