# Chaos-Lockpicking

Some Super Mario Maker 2 levels are locks. They open only to someone who enters a secret sequence: which blocks to hit, on
which bounces to duck. Everything after that is a chain reaction nobody can predict by eye. Players call them *chaos
locks*, and many have never been beaten.

This is a workshop for opening them, and it is made to be driven by [Claude Code](https://claude.com/claude-code): you
bring a course ID, Claude does the technical part, and you play the result on your Switch.

Two of the six levels studied here have been opened, and both answers can be played by hand:

| Level | How to play it |
|---|---|
| 3V8-C74-BMF "ForeverUncleared2(No Glitch/RNG)" | [levels/3V8-C74-BMF/HAND_GUIDE.md](levels/3V8-C74-BMF/HAND_GUIDE.md) |
| N7Q-04Y-GSF "Magikoopa Mania 3" | [levels/N7Q-04Y-GSF/solutions/README.md](levels/N7Q-04Y-GSF/solutions/README.md) |

## Using it

Open this folder in Claude Code and say what you want in your own words:

- "I want to beat level ABC-DEF-GHI."
- "Is my computer good enough for this?"
- "How do I play the solution for Magikoopa Mania 3?"

It starts with an honest look at the level. Many locks cannot be opened, and it will tell you so.

## What you need

- **To follow a finished guide:** a Switch and the game. Nothing else.
- **To open a new level:** your own copy of the game (with the 3.0.3 update) set up on a computer with
  [smm2recomp](https://github.com/smm2recomp/smm2recomp). An Apple-silicon Mac is tested. An Intel Mac and Linux should
  work and have not been tried; Windows would need WSL2.
- **To search for the answer:** any Windows, Mac or Linux computer. A graphics card of any make helps a lot.
  `python3 -I tools/hardware.py` says what yours can do. Tested so far on an Apple M3 Pro only.

## What is not in here

No game files, no keys, no way to get either, and no copies of anybody's levels. The tools read your own copy of the game on
your own computer and send nothing anywhere, except that they download the level you name from a public level database,
and look it up in the players' list of locks.

## How it works

1. **Analyze:** run the level in the real game code, find out what the input is and what is checked, and count the odds.
2. **Simulate:** write a small program that gives exactly the game's result for the locked room, thousands of times faster.
3. **Search:** try inputs until one opens it.
4. **Prove:** play the find from start to goal in the game.
5. **Teach:** write a guide a person can follow.

[AGENTS.md](AGENTS.md) has the details, and each folder under `levels/` the full story of one level, dead ends included.

## Credits

These facts about the game come from Geitje's `smm2-decomp` and `smm2-sim`, used with permission: the list of actor numbers in
`tools/smm2_names.py`, how a winged Lava Bubble flies and what a switch change does to it (CP6-K23-27G), and the Bill
Blaster's timers (RRB-LMG-Q4G). Those two projects are not public. To ask for access, join the
[MarioMaker Technicians Discord](https://discord.com/invite/32uDjaU), which is also linked from
[@bbmariomaker2](https://x.com/bbmariomaker2) on X.

## Legal

A hobby research project. Not affiliated with, endorsed by or connected to Nintendo. Super Mario Maker 2 and its characters
are trademarks and property of Nintendo. The levels belong to the people who made them; thank you for the puzzles.

The code and notes are under the [MIT License](LICENSE). smm2recomp is a separate project under the GNU GPL v3 and is not
part of this repo; the setup builds the hooks in `recomp/patches/` into your own copy of it, and a program built that way
falls under the GPL if you pass it on. Thanks to smm2recomp, and to the people who documented the course format
([Treeki](https://github.com/Treeki/SMM2Reversing), [0Liam](https://github.com/0Liam/smm2-documentation),
[JiXiaomai](https://github.com/JiXiaomai/SMM2)).
