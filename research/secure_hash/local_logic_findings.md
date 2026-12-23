# Local logic: first experiments

2026-11-11. Follows `stage0_findings.md`. The question, from `design_notes.md` section 5.2a: can tokens be XORed and
copied without the global ON/OFF bit, often enough to carry the 5,000 or so XORs of the smallest real cipher?

Five game runs (`local1` twice, `local2`, `local3`, `local4`), each one hidden recomp
instance at low priority, run one at a time. v3.0.3, NSMBU style, title-screen play, Mario standing still. No hook
was installed: results are read from screenshots (contact sheets, `tools/sheet.py`) and from the existing draw log.
Output is in `build/runs/<name>/` (git-ignored).

## Answer

**Local logic exists, and it is slow.** Three token interactions and a launcher work as hoped and none of them
touches the random generator. But tokens move at 0.5 to 1.5 px per update and sources produce one token every 180
to 190 updates, so one gate can do only about 130 to 250 operations in a whole attempt. The smallest real cipher
needs on the order of 9,000 local operations, which means 40 to 70 gates working continuously side by side, inside
one screen and about 100 loaded entities. That is at or past both limits, with no slack, for a 64-bit result.

So the conclusion of `design_notes.md` stands and hardens: a toy runs; 64 bits would take a machine that fills every
budget exactly; 128 bits is not available.

## What was observed

| # | Observation | Run | How sure |
|---|---|---|---|
| 1 | **Walkers turn around when they meet.** Two Goombas and a green Koopa in a closed corridor kept their left-to-right order for 900 updates while moving the whole time. Nobody is destroyed. | `local1` | Clear from 60 screenshots. |
| 2 | **A Bill Blaster loaded with a Buzzy shell fires a sliding shell.** First shot on update 59. The record is the one five built-in courses use: blaster id 13, child id 28 with child flags 0x06000044. | `local1` to `local3` | Clear. |
| 3 | **A blaster fires again only once its previous shell is gone**, on a fixed 190-update clock: shells appeared on updates 59, 249, 439, 629 when each was destroyed in between, and only on 59 when the shell survived (900 updates in `local1`, 700 in `local3`). | all four | Spawn updates are exact (draw log). "Only when the previous is gone" is the simplest reading of three runs, not a reading of the code. |
| 4 | **A sliding shell bounces between walls at about 1.5 px per update** (about 11 updates per tile), and bounces off a blaster's base. | `local1` | Speed is rough: from screenshots 15 updates apart. |
| 5 | **A shell hitting an ON/OFF switch from the side toggles it and bounces back.** Three hits about 260 updates apart all toggled. | `local1` | Clear. |
| 6 | **Two sliding shells that meet head-on destroy each other.** Both are knocked out on contact (about update 170) and fall off the screen. | `local2` | Clear; repeated with each new pair. |
| 7 | **A sliding shell destroys a walker and carries on.** One shell knocked out a Goomba and then a Koopa and kept sliding. | `local3` | Clear. |
| 8 | **A green pipe holding a Goomba produces one on update 30 and then every 180 updates.** | `local4` | Exact (draw log). |
| 9 | **A Goomba boxed in directly in front of the pipe's mouth does not stop it.** Both pipes produced on every tick; the extra Goombas pile up in the box. | `local4` | Clear for this arrangement. The clone's Rust code says a blocked mouth delays the spawn; that is not what happened here. |
| 10 | **None of this uses the random generator, except at birth.** Every new actor draws three values when it is created (return sites main+0x128712c, 0x1287184, 0x12871ac) and nothing afterwards: walking, sliding, bouncing, toggling a switch, killing and being killed all draw nothing. | all | Exact. |

Two side results:

- The three draws per new actor explain a line in `AGENTS.md`. N7Q-04Y-GSF's draws at these same three sites (a
  burst at arrival, "then 3 every 190 updates" from "some other actor") are actors being created, three draws each;
  the one every 190 updates is very likely its Bill Blaster at (70,12) firing on the same 190-update clock.
- A tall part is stored at the centre of its bottom row, not of its whole footprint. The first `local1` run had the
  blaster half a tile off and the game silently left it out. `tools/course.py` is fixed.

## What these give as logic

Writing a token's presence as a bit:

| Interaction | Function | Tokens | Reusable? |
|---|---|---|---|
| Walker meets walker | Both present: both return. One present: it goes through. So "A went through" is A AND NOT B, "A came back" is A AND B. Merging the two went-through exits gives A XOR B. | Conserved | Yes, indefinitely |
| Shell meets shell | Both present: both gone. One present: it carries on. Merging the exits gives A XOR B. | Two destroyed when both are 1 | Yes, if shells are resupplied |
| Shell meets walker | The walker survives only if no shell came: B AND NOT A. The shell is unchanged, so A is kept. | One walker destroyed when both are 1 | Yes, if walkers are resupplied |
| Shell hits switch | Global bit XOR A, at most once per 15 updates. The shell is kept. | Conserved | Yes |
| Blaster | Emits a fresh shell on its next 190-update tick if its last one was destroyed. A restoring source, and in effect an inverter with a delay. | Creates | Yes |
| Pipe | Emits a walker every 180 updates regardless. A clocked source of constants. | Creates | Yes |

That is a complete set: XOR, AND, NOT, copy (through a source), and constants, with or without the global bit. The
walker gate is the reversible "interaction gate" of billiard-ball computing; the blaster is the part that restores
tokens that logic consumes.

## Why it is not enough

Rates, from the observations:

- A source supplies at most one token per 180 to 190 updates: about 130 in the 25,000 updates available.
- A shell covers a tile in about 11 updates and a walker in about 32, so a gate a few tiles across cycles in 100 to
  200 updates even without waiting for a source.
- So one physical gate performs roughly **130 to 250 operations per attempt**.

Need, for Simon32/64 with two blocks (64 bits; `design_notes.md` section 3):

- about 4,900 XORs;
- 1,024 ANDs, which could go through the global bit instead (section 5.2a);
- copies: each state bit feeds about three gates, so roughly 3,000 copy operations;
- in all about **9,000 local operations**.

9,000 operations at 130 to 250 per gate is **40 to 70 gates running for the whole attempt**, each with its source,
its corridors and its tokens in flight, plus 128 bits of state in transit. The space where actors run is about
1,000 tiles and the loaded-entity cap about 100. A gate with a blaster and its lanes is 20 to 40 tiles and several
entities. On paper that is one to three times the space and more than the entity cap, before any allowance for
crossing lanes, timing margins or the input and comparison logic.

Stated as a budget: local logic offers a few thousand gate operations per attempt at the very most, and the smallest
real cipher needs about nine thousand.

## What was not tested

- Shells passing or being stopped by dotted-line blocks (assumed from how the blocks work).
- A walker gate with merged exits actually built; only the turn-around was seen.
- The loaded-entity cap, and whether shells or blaster-fired parts count toward it.
- Exact speeds and collision timing (needs the hook, which is still not installed).
- Other game styles, other pipe colours (which set the interval), and normal course play.
- Whether a blaster's clock is the same for every blaster in a course (the two in `local2` fired together).

## Where this leaves the project

1. **"Uncrackable" is not achievable in SMM2.** Two independent engine facts cap the computation: about 2,000
   global-bit toggles per level, and a few thousand local gate operations per level. SHA-256 and SHA-3 are beyond
   both by one to two orders of magnitude; a 128-bit lightweight cipher by a factor of several.
2. **64 bits is at the outer edge of both caps at once.** It would need the global bit used for nothing but ANDs,
   dozens of local gates packed into one screen, and every budget filled exactly. Nothing beyond single interactions
   has been shown to work.
3. **A toy is buildable**: a 16-bit cipher in Simon's shape on the global bit alone, or a small shift register on
   local gates. It would prove that a real cipher structure runs in the game and would have no security.
4. What the existing "chaos locks" rely on, unanalysed physics with small outputs, remains the only way anyone has
   made a level hard to open, and this repo's work on N7Q-04Y-GSF shows how that fails.
