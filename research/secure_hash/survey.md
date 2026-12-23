# Computing mechanisms in Super Mario Maker 2: a survey for hash-lock design

Written 2026-11-11. Companion files: `design_notes.md` (feasibility) and `simulator_plan.md`.

The question behind this survey: what does SMM2 offer for building a lock that evaluates a real
cryptographic function of the player's input, and what has the community already built? It is
organised by what a hash needs: state, logic, input, (no) randomness, and the limits that bound
all of it. Prior art is at the end.

## How to read the sources

Every claim about game mechanics carries one of these tags. When this file was first written
nothing in it had been tested in the game. Items tagged [run] were added afterwards from this
project's own game runs.

| Tag | Meaning |
|---|---|
| **[repo]** | Established in this repository against the real game code (smm2recomp, v3.0.3) and recorded in `AGENTS.md`. The strongest evidence here. |
| **[code]** | Read from the v3.0.3 code image in stage 0 (`stage0_findings.md`), after this survey was first written. The ON/OFF toggle rule and the block colours were then confirmed in one game run (section 7 there); the other [code] items are static readings. |
| **[run]** | Seen in this project's own test courses in the game (v3.0.3, NSMBU style, title-screen play, 2026-11-11 and 12). The run is named; details are in `local_logic_findings.md` and `compound_mechanics.md`. One run each unless it says otherwise, and not checked in normal play. |
| **[file]** | Read directly from the local course file or its listing (`courses/N7Q-04Y-GSF/`). |
| **[transcript]** | Stated in Ceave Gaming's video on the level (link under Sources; read from its transcript, which is not in this repo). A claim by a community expert, not checked here. |
| **[recomp-doc]** | `reference/smm2recomp/docs/formats/smm2-course.md`. That project says it verified the format against 730 courses. Read, not re-checked. |
| **[recomp-sim]** | smm2recomp's own Rust reimplementation of the game (`reference/smm2recomp/core/crates/sim`, `core/crates/editor`, `DECISIONS.md`). Its comments say which numbers were read from the v3.0.3 executable and which were guessed. An independent project's reading, not checked here, and its engine is approximate. |
| **[web]** | A page a research sub-agent opened; link given. The pages were read through a summarising fetch tool, so wording is paraphrase. I did not re-open them. |
| **[snippet]** | Seen only in a search-result snippet. Weak. |
| **[lore]** | Community lore or my own recollection with no source found. Treat as a hypothesis. |
| **[inference]** | My reasoning from the items above. |

Research limits: Reddit, Fandom wikis, GameFAQs, YouTube descriptions and several press sites
could not be opened, and the web tools ran out of quota before every check was done. The
primary community sources for contraption tech (Reddit guides, Discord threads, videos) are
therefore under-represented. One page (`tcrf.net/Super_Mario_Maker_2`) returned text addressed
to AI agents instead of content; it was discarded and nothing from it is used.

---

## 1. Bit storage and state

What can hold a bit over thousands of frames, how many, and how it is read.

| Holder | Capacity | Write | Read | Persistence | Source and confidence |
|---|---|---|---|---|---|
| **Global ON/OFF state** | 1 bit per course | Toggle only, and rate-limited: a hit sets a request, one request is applied per update, and a toggle starts a 15-update cooldown during which further hits are discarded [code]. So it is a T flip-flop that can change at most once per 15 updates, about 2,000 times in a level. | Free fan-out: every dotted-line block, Y-junction track and red/blue conveyor reads it at once (in SM3DW also red/blue spike blocks and ON/OFF trampolines). | Not saved by checkpoints [snippet]. Cannot be switched after the goal [web]. | One global bit: [web] MIT paper ("flip a global on/off state"), MarioWiki ON/OFF Switch. Course-wide rather than per area: [web] two multiplayer community docs ("not locked to subworld/mainworld"); a GameFAQs answer agrees [snippet]. Starts ON: [recomp-sim], [code]. One byte in one object for the whole course [code]. High confidence it is a single bit; medium that it survives a single-player area change. |
| **P-switch state** | 1 timed bit per course | Press a P switch: sets it and (re)starts the timer. Cannot be cleared early. Each P switch object is used up. | Swaps every coin and brick block, toggles P blocks. | Lasts until the timer ends. 540 frames, restarted by a press while active [code]; [recomp-sim] has the same figure. MarioWiki only says "about 10 seconds" [web]. Continues until the course ends once the goal is reached [web]. | Course-wide: [web] same multiplayer docs. In SMM1 it was local to the screen [web, MIT paper]. Medium confidence on scope, low on the frame count. |
| **Tile state (write-once)** | Up to 2,000 blocks and coins per area | Destroy a brick (shell, explosion, Thwomp, big Mario), collect a coin, spend a ? block, reveal a hidden block, melt ice. One direction only. | Passability: something gets through or does not. | Tiles are not actors ("blocks and coins only become live actors when they have wings or are on a track" [recomp-doc]), so they should not depend on the camera [inference]. Leaving through a pipe resets the area left [web, community doc]. | Used as the output register of today's "chaos locks" ("which bricks were broken" [web, Psycrow]). That a rewritable tile bit exists: unknown. Medium. |
| **Entity present or absent** | Bounded by the entity caps (section 5): 100 placed, about 100 loaded | Release, block, or kill the entity. | It arrives somewhere or not. | Only while loaded (section 2, failure modes). | Shelmet = 1, no Shelmet = 0 in Helgefan's SMM1 calculator [web]; Bob-ombs as bits in Trousers' adder [web]. High that it works at small scale. |
| **Entity count on a tracked platform** | A small integer | Spawn one, remove one. | Zero test: a path that kills Mario if any is present. | Things on tracks are "global": they never despawn. | The MIT paper's counter gadget for SMM2: Goombas on a track-mounted platform, increment through an ON/OFF-gated pipe, decrement with P switch, Thwomp, seesaw and clown car [web]. Assumes unbounded enemies. |
| **Position or phase of a track rider** | One value per rider (position along the track, direction) | ON/OFF Y-junctions steer it. | Where it is when something else samples it. | Global (never despawns) per the "global ground" rule: "an object becomes global if it is on Tracks, or is on top of another global object" [web, MIT paper citing a Reddit guide; a community tracker doc agrees]. | Rider speed 0.75 px/frame, 1.5 with wings [recomp-sim]. "Global ground and track memory" was the subject of a 2018 Ceave video on SMM1 [snippet]. Medium. |
| **Shell bouncing in a cell** | 1 bit per shell | Kick it in, or stop it. | It hits something each pass. | A sliding shell is culled later than other actors (cull box half-width 160 px instead of 32) [recomp-sim]. | [lore] as a memory cell; no sourced design found. |
| **Shell lying on a platform or a belt** | 1 bit per shell | Placed in the course, or dropped by a pipe (one at a time while it lies at the mouth). A belt carries it at the belt's speed, and every ON/OFF belt reverses on one toggle. A sliding shell removes it. | A walker that walks into it turns back; with no shell there the walker carries on. The shell does not move. | While loaded. | [run] `m14` (3 of 3 walkers turned back), `m11`, `m4x`. |
| **Red Koopa pacing a ledge platform** | 1 bit per Koopa | Placed, or from a pipe. A sliding shell removes it. | A walker that meets it turns back and leaves by the end it came from; with no Koopa it leaves by the far end. The Koopa stays. | While loaded. | [run] `m9`, `m9b`: 3 of 3 each way. A walker set down behind the Koopa would miss it [inference]. |
| **Snake blocks, liquid level, autoscroll camera** | A pre-programmed path or a ramp in time | Fixed at build time. | Position at a given time. | Snake blocks are global [web, community tracker]. | Useful as clocks and timers, not as writable state. 5 snake blocks per area, 120 nodes each [recomp-doc]. |
| **Counters the game keeps** | Coins, score, keys, one clear-condition counter per course | Game events. | The clear condition compares one counter with a threshold. | Course-wide. | N7Q-04Y-GSF uses "defeat at least 15 Magikoopas" as its comparator [file]. One clear-condition counter per course [recomp-doc]. |
| **Mario himself** | Power-up state, held item, position | The player. | Geometry. | Survives area changes. | [lore]. |
| **The area's random generator** | 128 bits, but only advanceable | Each draw steps it. | Whatever behaviour consumes the next value. | Per area; the main area's starts from a fixed default state. | [repo]. See section 4. Not usable as writable memory. |

What this adds up to [inference]:

- There is exactly one freely readable, freely fan-out bit (ON/OFF). It can only be toggled, and
  only once per 15 updates [code]. Everything else is either write-once (tiles), timed (P), or
  an entity that has to physically travel to where it is read.
- Bulk state has to live in entities or in write-once tiles. Entities are capped at about 100
  loaded at once (section 5), which is the tightest constraint on a hash's state size.
- Added after the runs of 2026-11-12: an entity bit can be read without being used up. A walker is
  turned back by a lying shell or a pacing red Koopa and leaves by a different exit, and the
  stored bit stays [run `m9`, `m14`]. That removes most of the need to copy bits.
- No sourced latch or flip-flop design with stated size and timing was found. The closest are
  the MIT counter gadget and Ceave's SMM1 "binary storage" video, which could not be opened.

## 2. Logic

### 2.1 What has been built (sourced)

| Construction | Signal carrier | What is known | Source |
|---|---|---|---|
| AND, OR (and NOT) gates feeding a 3-bit adder, divide-by-10 and a 7-segment decoder (SMM1) | Shelmets | Four stages: input with binary conversion, addition, division by 10, BCD-to-7-segment display. About two to two and a half minutes for one sum. | Helgefan, "The Cluttered Chaos-Calculator" [web: Kotaku, Hackaday, Fossbytes, Siliconera]; NOT gates [snippet] |
| 1-bit adder (SMM1) | Bob-ombs through P-switch gates | "You can only add 0s and 1s." | Trousers [web: SlashGear, Shacknews] |
| AND, OR, NOT, XOR tutorial with blueprints (SMM1) | Not stated | A 2018 video, attributed to Ceave Gaming by inference; blueprints at imgur.com/a/dYqlX. | [web, third-party repost] |
| AND/OR tutorial (SMM2) | Not retrieved | "How to make Logic gates in Super Mario Maker 2" by EllipticGamer. | [web: title only] |
| Add or subtract two numbers 0 to 9 (SMM2) | Winged Bob-ombs destroy blocks to show the answer | About 3.5 minutes [snippet]. | Helgefan, "The Cluttered Chaos-Calculator 2" [web: Nintendo Life, SVG] |
| Counter with increment, decrement and zero test (SMM1 and SMM2) | Goomba count on a tracked platform | Reusable, built to prove undecidability, assumes unlimited enemies and time. | MIT Hardness Group [web] |
| Door gadget (open, close, traverse) | Brick blocks and one-way walls; in SM3DW Spinies, ON/OFF switches, keys, warp boxes | Built to prove PSPACE-hardness with unbounded level size. | MIT Hardness Group, "Thirteen Doors" [web] |
| Digit-entry combination locks | POW blocks to enter digits; a Bob-omb opens the wall only if all are right | Not computation: a comparison against a stored code. | PangaeaPanga [web: Game Informer, Vice] |

**No source gave a gate's size in tiles, its object count, or its delay in frames.** The scale
of the largest sourced machines is a few bits and on the order of ten to a hundred gate
evaluations per level, taking minutes [inference from the descriptions]. No sourced CPU,
multiplier, cellular automaton, tic-tac-toe machine or sorting level was found, though several
are rumoured [lore].

### 2.2 Native primitives worth building on [inference, unverified until simulated]

These follow from the mechanics in section 1. None has been tested here.

| Operation | How | Notes |
|---|---|---|
| **XOR** | Each hit on an ON/OFF switch toggles the global bit, so the bit accumulates the XOR of every event that hits a switch. | Only for hits at least 15 updates apart: two hits on one update count once, and hits during the 15-update cooldown are lost [code]. This caps the bit at about 2,000 XOR events per level. |
| **AND** | An entity passes a dotted-line block (or takes one branch of a Y-junction) only when the global bit has the right value: output = entity AND global bit. | The other colour gives AND NOT. |
| **Fan-out of the global bit** | Free and simultaneous. | This is also the hazard: every reader in the course sees every toggle. |
| **Fan-out of an entity bit** | Not free. An entity is one token; copying needs a fresh entity released under control of the first. | Conservative logic: tokens are neither created nor destroyed unless a spawner or a kill is added. But see the next row: a stored bit can be read any number of times. |
| **Read a stored bit and keep it** | A walker sent across a platform that holds a lying shell or a pacing red Koopa is turned back and leaves by the end it came from; without the stored bit it leaves by the far end. It is the same from either side, so a set bit reverses the walker and a clear bit lets it pass. | One meeting gives walker AND bit at one exit and walker AND NOT bit at the other. [run] `m9`, `m9b`, `m14`, `m16`, `m16b`. |
| **XOR and AND of two stored bits by one walker** | Two such cells one above the other. With a ledge and wall under each end of the upper cell to turn the walker and drop it on the lower one, the walker leaves the lower cell to the right when the bits are equal and to the left when they differ. With a catch ledge under one end only, it reaches the right-hand exit only when both bits are set. | [run] `x00` to `x11` (8 of 8 walkers), `a00` to `a11` (10 of 10). Both bits remain. About 370 to 450 updates a pass at walking speed. |
| **One output bit of a cipher round** | A column of five such cells, the AND arrangement on the first two: one walker ends on the left or right according to (a AND b) XOR c XOR d XOR k, the round function of the Simon cipher for one bit. | [run] `r0000` to `r1111`: all 32 settings of the five bits correct. 900 to 1,280 updates a pass; the column is 11 tiles by 22 rows. A cell cannot be under five tiles on the grid, because a walker lands about 0.7 tile past the ledge it walked off. |
| **Write a bit** | A red Koopa turns round at ledges, so one set down on a plain platform stays there as a stored bit. A belt carries it off a ledge all the same, which is how it is moved. | [run] `m21` (turned back by a lying shell, carried off by a belt, landed on a platform and stayed 500 updates), `m19`. |
| **Global clock** | A shell in a three-tile pit between two ON/OFF switches toggles the state every 25 updates; in a two-tile pit every 28, because every other hit falls in the cooldown. | [run] `m20`, `m20b`. |
| **A whole word on one toggle** | Every walker standing on a red dotted-line block drops on the same toggle, and every ON/OFF belt reverses on it. | [run] `m6` (five Goombas), `m11` (two belts, both directions). |
| **Clear a word** | One sliding shell knocks out every walker and every lying shell in its lane and keeps going. | [run] `m2`, `m4x`, `m6`. |
| **Walker to global state** | A bob-omb lit by a burner blows up about 230 updates later and the blast toggles an ON/OFF switch beside it. A big Goomba landing on a P switch presses it. | [run] `m13`, `m10`. The blast also destroys hard blocks and bricks within two tiles. Small walkers landing on a P switch, and a sliding shell hitting one, do nothing [run] `m10b`, `m10`. |
| **Entity meets entity** | Walking enemies turn around when they meet; a sliding shell kills a walker and carries on; two sliding shells destroy each other. | All three confirmed in game runs after this survey was written (`local_logic_findings.md`). They are local interaction gates that need no global bit and no randomness, at the price of consuming or reflecting tokens, and they are slow: about 0.5 px per update for walkers and 1.5 for shells. |
| **Token sources** | A Bill Blaster loaded with a Buzzy shell fires a sliding shell on a 190-update clock, but only when its previous shell is gone; a pipe holding a walker produces one every 60, 120, 180 or 240 updates by colour (red 60, green 180, blue 240 seen), at most 10 alive. | Confirmed in the same runs and in `m1`, `m8`, `m9`. A part in front of a pipe's mouth did not stop it. A pipe holding a Buzzy shell gives a lying shell, not a sliding one, and only one while that one exists; a pipe holding a red Koopa likewise gave one [run] `m8`, `m15`, `m21`. Either is replaced about 50 to 60 updates after a sliding shell knocks it out [run] `m22`. Neither pipes nor blasters did anything off screen [run] `m12v`, `m12h`, `m12c`. |
| **Write-once tile logic** | A shell or explosion removes a brick; later traffic passes or not. | One use per tile. This is how the chaos locks' kill checks and PangaeaPanga's locks work. |
| **Kill on re-solidify** | An entity standing in a dotted-line or P block cell when it turns solid is destroyed. | N7Q-04Y-GSF's final check: P blocks solid on update 10103, dotted-line blocks on 10105, Magikoopas in bob-omb cells die [repo]. |
| **Counter** | The MIT gadget. | Bounded by the entity cap in a real course. |

Speeds that set propagation delay. Measured [run]: Goomba 0.50 px per update (32 updates per
tile), sliding shell 1.48 (10.8), slow belt 1.00, fast belt 2.00. Belt speed adds to whatever is
on the belt (a Goomba on a fast belt 2.5, a sliding shell 3.5), and nothing advances against a
belt: walkers and sliding shells end pinned at its downstream end (`m4`, `m4z`, `m11`). Still
[recomp-sim] and unchecked: track rider 0.75 px/frame, winged rider 1.5. Fall speeds are not
measured.

### 2.3 Failure modes

| Failure mode | What is known | Source |
|---|---|---|
| **Loading zone** | Enemies spawn when the "relevant screen" (about four blocks beyond the visible one) first covers them and despawn on leaving it. The view is 24 x 13.5 tiles. A more exact reading: spawn when the spawn box touches the view extended by 47 px left/right and 31 px up/down, re-arm after leaving the view extended by 48 px, despawn when the cull box (half-size 32 px, 48 for big, 160 x 32 for a sliding shell) grown by 80 px misses the view; in horizontal areas both zones are extended by 1000 px vertically, which covers the full 27-tile height. | Four blocks: [web, MIT paper, "typical of Mario games"]; "about 4 blocks" [snippet]. Exact figures: [recomp-sim], read from the binary by that project, unchecked. |
| **Measured here** | With Mario standing at the start: walkers above the screen were loaded and running up to row 25 of 27 (eight of eight created on update 0; one walked off a ledge at row 20 and fell into view). Beside the screen, two of eight walkers boxed in one to eight tiles past the edge were created, which fits the 47 px figure. Pipes and Bill Blasters above or beside the screen did nothing. | [run] `m12b`, `m12c`, `m12v`, `m12h` |
| **Observed in this repo** | When Mario took the door out of N7Q's lock (47 tiles away, same area), all 16 Magikoopas were destroyed on the update he arrived and the generator went quiet. So ordinary actors really are unloaded by distance. | [repo] |
| **What stays loaded** | Things on tracks, things standing on them, things held by claws, snake blocks, bosses, Yoshi. Not global ground: Thwomps, Munchers, skewers, lifts, semisolids, conveyors, pipes, ON/OFF blocks. Patched out of being global ground: icicles, one-way walls, fire bars, burners. | [web, community tracker by Black60Dragon; MIT paper] |
| **Off-screen interaction** | Off-screen enemies can still act on things, for example a Thwomp hitting an off-screen P switch. | [snippet] |
| **Entity caps** | No more than 100 entities can be spawned at once (winged coins exempt); a 1,024 sprite limit exists and exceeding it freezes the game. With no free slot a Magikoopa spawns a coin instead of an enemy. | [web, MarioWiki glitch list]; Magikoopa detail [snippet] |
| **Pipe spawners** | A pipe keeps producing its content only while on screen, with a first delay, interval and retry time set by pipe colour, a cap on how many of its spawns are alive (10; 1 for a red Koopa), and no spawn while something blocks the mouth. | [recomp-sim], unchecked |
| **Overlapping parts, or blocks only** | A course in which two parts overlap is refused: the game shows its blank course instead, with no message. So is a course holding nothing but blocks (`m0`). A conveyor belt is stored at its left-end tile, so a belt written with the middle of its footprint lands on its neighbours. | [run] nine refused courses, `m4x`, `m0`; seen on the title screen only |
| **No queueing at a belt's end** | Things a belt drives against a wall end up overlapping in one spot: two lying shells, or a shell and a Goomba. | [run] `m18` |
| **Blasts break the machine** | A bob-omb's blast destroys hard blocks and bricks within two tiles (steps sideways plus steps up or down); the ON/OFF switch itself survives. | [run] `m13` |
| **One global bit for everything** | Any toggle flips every dotted-line block, junction and conveyor in the course; readers read one shared byte. A circuit that uses the bit for two purposes must separate them in time. | [code]; dotted-line blocks and two ON/OFF belts changed within the same 4 updates [run] `m11`, `m6` |
| **Dropped hits** | A hit within 15 updates of the last toggle does nothing, silently. A contraption that hits switches faster than that loses events. | [code] |
| **Area changes** | "Everybody going through a pipe resets the world they just left." The other area is not simulated while Mario is away (inferred, not stated). | [web, community docs] |
| **Update order** | In N7Q's lock the Magikoopas draw in order 15 down to 0 on a normal update and 0 to 15 on the arrival update. Order matters whenever two things act on the same frame. | [repo] |
| **Hidden coupling through the random generator** | Many objects draw from the area's generator (section 4), so adding an unrelated object can change another's behaviour. | [repo] |
| **Version behaviour** | Some fixes are "local patches": new courses get the new behaviour, old courses keep the old. The course records its game version. | [web, community tracker]; version fields [recomp-doc] |
| **Cheese** | An unintended way through. Of the 98 lock-type levels in the community's tracking sheet, most are marked "got cheesed". | [web, Thunderbird's spreadsheet] |
| **Float drift** | Positions are 32-bit floats [repo]. Whether a periodic contraption stays exactly periodic for 30,000 frames is untested. | [inference] |

## 3. Player input channels

| Channel | Bits and rate | Status | Source |
|---|---|---|---|
| **Duck or not on a note block or bumper (NSMBU style only)** | 1 bit per bounce, one bounce per 60 updates. The effect is one draw from the area generator (a 1-in-3 pose pick) or none. | Used by N7Q-04Y-GSF. Reproduced exactly in this repo. | [repo], [transcript] |
| **Bounce timing by swim presses** | Landing gaps of 57 to 266 updates were produced with A presses (48 with a timed jump). The only thing that matters to the lock is the list of updates on which a bounce draws. | A second, unintended channel in the same level. Any design must assume the player controls timing as well as the intended bit. | [repo] |
| **Hit or do not hit an ON/OFF switch** | Would feed a bit straight into the global bit as an XOR. Rate unknown. | Proposed here; not found in a sourced level as an input method. | [inference] |
| **Digit entry by position** | A few bits per choice (PangaeaPanga: POW blocks pick digits; ShiroVM's "Longest Passcode Level" claims 10^566 codes; "Cyber Security 102" is 8^83). | Works, but these compare against a code stored in the level, so reading the level file breaks them. "101" was solved quickly, possibly that way. | [web, Vice, Game Informer] |
| **Chaos-lock inputs** | Any input sequence that perturbs a physics section; one lock is described as using duck, neutral, left or right on note-block bounces. | The current community state of the art (section 6). | [web, Psycrow's paste; the four-way input detail was not re-checked] |
| **Write tiles directly** | Mario breaks or leaves each of a row of bricks. Faster than one bit per second and the result persists. | Proposed here. | [inference] |

Rates [inference unless tagged]: a human on a 60-update clock enters about one bit per second.
The maker of N7Q-04Y-GSF cleared it on the first clear-check attempt in 195.362 seconds [file].
A programmable controller or a TAS setup can use any clock the level offers; TAS-nx replays
scripts on a real Switch [web], yuzu had script playback [snippet], and smm2recomp takes pad
scripts [repo]. The community treats TAS-uploaded levels as out of bounds (Team 0% excluded
"Trimming the Herbs" once it was revealed as TAS-made) [web, Wikipedia].

**Is the input observable?** This matters more than any property of the hash.

- The course file and listing publish the maker's clear-check time in milliseconds and the
  number of clear-check attempts (header 0x20 and 0x1C; `upload_time` in the listing). For
  N7Q-04Y-GSF: 195362 and 1 [file]. A lock whose run length depends on the secret would leak
  through this field, so the run length must be constant.
- Ninji ghosts store positions sampled every four frames, not inputs. The author of that
  analysis says input replays are recorded somewhere in SMM2 without giving detail [web,
  TGRCode's blog]. The key tables this repo's decryptor came from include one for replays
  [repo]. Whether Nintendo's servers keep an input replay of a clear check or a first clear is
  **unknown**. If they do and it ever becomes readable, the secret is exposed whatever the
  function is.
- TGRCode's API has no replay or input endpoint; it has ninji ghosts, play and death records,
  first-clear and world-record holders [web].
- Normal clears cannot be watched in the game [lore].

## 4. Randomness

What is established [repo, v3.0.3]:

- `sead::Random` is plain xorshift128. Each area has its own generator. The main area's starts
  from the fixed default state whatever the global seed is, and nothing draws from it until
  actors are active.
- The stream is therefore fixed and public. Input cannot change the values, only who reads
  which value. In N7Q-04Y-GSF a normal bounce discards one value.
- Consumers seen on the lock's generator: Magikoopas (13 call sites: wait timers, target picks,
  shot angle), the NSMBU bounce (one pose pick), and other actors (3 draws every 190 updates
  from one site, 51 or 105 at arrival; Koopas and bob-ombs are among the actors that draw there).
- So even plain walking enemies draw. A draw is harmless only when nothing whose behaviour
  matters reads the same stream afterwards.
- The player draws too, on land, in NSMBU style: in an otherwise empty test course the area's
  generator made one draw on every update Mario walked and one per jump, and nothing else drew
  from it (`stage0_findings.md` section 7). The jump draw is at the same site as the note-block
  bounce draw. Other styles are untested.

What the community says:

- Magikoopa randomness is "the same PRNG used for everything else" (comex, 2019) [web].
- Outcomes repeat when inputs repeat; clown-car direction, coin drops and Hammer Bros were
  tested by Ceave in 2019 [web, Kotaku]. In SMM2 the start seed is the same for a level every
  time [snippet].
- Draws named in the video: a clown car poked by a spike (left or right), clown-car blinking,
  and Magikoopas raising the wand, shooting, spawning, teleporting and failing to teleport.
  It also says player inputs do not touch the generator while Mario swims, which implies some
  do on land [transcript].
- One maker's working list of "deterministic chaos" parts: seesaws, winged Lava Bubbles, Chain
  Chomps, springs, stars, bob-ombs; coin bounces may involve the generator [web, Wyrm's
  write-up; a maker's claim, not reverse engineering].
- No public list of which SMM2 objects draw random numbers was found. This repo's findings are
  ahead of the public record.

**Does randomness help a hash lock? No.** [inference]

- A hash must be a fixed function of the input. The generator's stream is a public constant, so
  it adds no secrecy; it can only add ways for the input to act that the designer did not
  intend.
- The weak lock studied in this repo is weak for exactly this reason: the mixing is done by a
  linear generator with a fixed start, and input only shifts readers along a fixed tape.
- The rule for a hash design: every component passes a draw audit. Log draws by call site while
  the component runs; either there are none, or none of them can reach anything the circuit
  reads. Avoid Magikoopas, clown cars, Hammer Bros, Lakitus, Bowser, and NSMBU bounces, and
  treat every other part as a suspect until audited.
- The NSMBU style is not needed for a hash lock. Its bounce draw is what N7Q's input relies on,
  and a hash lock takes input another way.

## 5. Hard limits

| Limit | Value | Source and confidence |
|---|---|---|
| Areas per course | 2 (main and sub) | [recomp-doc], [web, 0Liam]. High. |
| Horizontal area | 27 tiles tall, 24 to 240 wide | [recomp-doc]; 240 x 27 [snippet]. High. |
| Vertical sub-area | 48 wide, 28 to 168 tall in steps of 7 | [recomp-doc]. N7Q's own sub-area is vertical with bounds 768 x 448 px = 48 x 28 tiles [file]. Medium-high. |
| Visible screen | 24 x 13.5 tiles | [recomp-sim]. High. |
| Object records per area | 2,600 | [recomp-doc], [web, 0Liam and toost `level.ksy`]. High. |
| Ground tiles per area | 4,000 | Same. High. |
| Track pieces per area | 1,500 | Same. High. |
| Clear pipes / snake blocks / ! blocks / track blocks / Piranha Creepers / icicles / sound effects per area | 200 / 5 / 10 / 10 / 10 / 300 / 300 | Same. High. |
| Editor: enemies and gizmos per area | 100 (includes ON/OFF switches, P switches, springs, Thwomps, and any block or coin given wings or put on a track) | [recomp-sim] editor rules, from the v1.0.0 placement check; [web, kamigame.jp]. Medium-high. |
| Editor: blocks and coins per area | 2,000 | Same. |
| Editor: terrain parts per area (pipes, semisolids, bridges, conveyors, vines, slopes) | 200 | Same. |
| Editor: power-ups / signs and one-way walls per area | 100 / 100 | Same. |
| Editor: doors / warp boxes / checkpoint flags per area | 8 doors (4 pairs) / 8 / 1 | [recomp-sim]; "4" [web, kamigame.jp]. Medium. |
| Not counted by the editor | Parts inside blocks, Bill Blasters, Lakitus and pipes | [recomp-sim]; pipes [snippet]. Medium. |
| Runtime: entities spawned at once | 100; winged coins exempt | [web, MarioWiki glitch list]. Community names: "Entity Limit A" (placed) and "B" (loaded) [snippet]. Medium. Which carriers count is not established. |
| Runtime: sprite limit | 1,024; the game freezes beyond it | [web, MarioWiki glitch list]. Medium. |
| Custom autoscroll | Up to 10 changes per area | [web, MarioWiki]. |
| Timer | 10 to 500 seconds in steps of 10 | [web]; [recomp-sim] editor settings. High. |
| Frames per timer count | "Exactly one second" stated for SMM1; 60 updates per count in SMM2 is assumed, not sourced | [web] / [lore]. Needs one measurement. |
| Budget in frames | 500 x 60 = 30,000 updates at most | [inference] |
| Over-limit courses | "If the amount of any element exceeds its limit, the level will be corrupted." The game has a corrupt-course check. | [web, MarioWiki]; the check exists [recomp-sim, `mods/relax.py`] |
| Upload | The maker must clear the course, in one life, from the start and from each checkpoint | [snippet] for SMM2; [web] for SMM1. High in practice. |
| Clear conditions | One per course. Said to be incompatible with checkpoints. | [recomp-doc]; [snippet]. |
| Versions | 1.0.0 (2019-06), 2.0.0 (2019-12, adds P block), 3.0.0 (2020-04, adds SM3DW dotted-line block), 3.0.3 (2024-02, last). The course header records a version bit field and the clear-check version; N7Q-04Y-GSF has bit 5 and value 5, the highest the format defines. | [web, MarioWiki]; [recomp-doc]; [file] |
| Servers | Still accepting uploads on 2026-09-13 (a listed course has that date). No shutdown announcement found. | [web, TGRCode] |
| Simulation model | Online play sends only controller inputs and waits for them, which implies a deterministic frame-stepped simulation. Whether single-player slowdown exists or changes outcomes is unsourced. | [web, OatmealDome] / [lore] |

What the limits imply (worked through in `design_notes.md`):

- **Time**: at most 30,000 updates, less the time to enter the input.
- **Space that computes**: ordinary actors live only within a few tiles of a 24 x 13.5 tile
  view (full height in a horizontal area). The 240 x 27 area is mostly storage for tiles and
  tracks unless the camera moves. Measured [run `m12b`, `m12c`]: walkers run through the whole
  27-row height and about three tiles either side of the view, so about 30 x 27 tiles, but pipes
  and Bill Blasters only work on screen.
- **Live tokens**: about 100 loaded entities, and 100 placed "enemies and gizmos" per area,
  which includes every ON/OFF switch.
- **Cheap resources**: 2,000 blocks, 4,000 ground tiles, 1,500 track pieces and 100 one-way
  walls per area.
- One global bit, one timed global bit.

## 6. Prior art

### 6.1 Computers

| Level | Maker | ID | What it does | Source |
|---|---|---|---|---|
| The Cluttered Chaos-Calculator (SMM1) | Helgefan (Hackaday credits "Robin T") | 705C-0000-01B3-FE78 | Adds two numbers 0 to 7 with a decimal display; about two minutes | [web: Kotaku, Hackaday, Siliconera] |
| The Cluttered Chaos-Calculator 2 (SMM2) | Helgefan | C81-8H4-RGG | Adds or subtracts two numbers 0 to 9 | [web: Nintendo Life, SVG] |
| Binary adder (SMM1) | Trousers | 2DE4-0000-01B3-642B | 1-bit addition | [web: Shacknews, SlashGear] |

Rumoured but not found with a source: CPUs, cellular automata, tic-tac-toe machines [lore].

### 6.2 Locks

The community's word for the current generation is **"chaos lock"**. "Millennium lock" appears
only in Ceave's video ("[transcript]"); it was not found anywhere else.

| Level | Maker | ID | Type and status | Source |
|---|---|---|---|---|
| Magikoopa Mania 3 | WΑLUIGΙ | N7Q-04Y-GSF | RNG chaos lock. Uploaded 2025-12-17. 0 clears. This repo's target. | [file]; [web, tracking sheet] |
| Magikoopa Mania 1, 2; スーパードングリ | Same | LGN-544-TLF, VX7-DB5-7XG; T4L-1VW-Y3G | Chaos locks, not beaten. The last was uploaded 2026-09-13. | [web, tracking sheet, TGRCode] |
| ForeverUncleared2 (No Glitch/RNG) | Wyrm_slayr (listed uploader "Hawke_") | 3V8-C74-BMF | Physics chaos lock, uploaded 2024-02-29, 0 clears in 7,465 attempts. Its predecessor B03-VVY-QNF "got cheesed". | [web, TGRCode, tracking sheet] |
| Others by Wyrm_slayr | | SM9-3XQ-6YF, 1Y2-LB7-HNF | "Chaos Take The World": just over 2^303 inputs, 300-bit output, by the maker's count. | [web, Psycrow's paste, Wyrm's write-up] |
| A little hunk of chaos; F | Psycrow | 9DN-B4P-RHF; RRB-LMG-Q4G | Chaos locks, unbeaten. | [web] |
| Two locks by Thunderbird | Thunderbird | KS4-GH5-85G, 1PB-BHW-4KF | RNG-based, up to 252 Goombas. | [web, Psycrow's paste] |
| A Well Kept Ceavecrete. | Ceave | S7H-1G3-M0H | Cheesed; 7 clears. About 2^165 inputs but only about 10^33 outputs by Wyrm's count. | [web] |
| Do Not Trust One-Way Doors. | Ceave | 7DD-VC1-D0G | **Broken by a collision search**: Waluigi and Claire (Exa) ran automated emulator attempts and data analysis and found a second input that works. 10 clears. | [web, Psycrow's paste, TGRCode] |
| The Lovely Little Lava Lock | Ceave | CP6-K23-27G | Unbeaten, "cheeseable". | [web, tracking sheet] |
| Cyber Security 101 / 102 | PangaeaPanga | 6SQ-DLG-Y2G / 345-X0G-2PG | Stored-code combination locks (two 8-digit numbers; 8^83). 101 was solved quickly, possibly by reading the level file. | [web, Vice, Wikipedia] |
| Longest Passcode Level | ShiroVM | LNL-2NL-W6G | Stored code, 10^566 combinations by design. | [web, Vice] |
| Lucky Draw (SMM1) | Phenotype | not found | Pure luck, about 1 in 7.5 million; first legitimate clear in 2019 by automated restarting. Sources disagree on who. | [web, Bleeding Cool]; [snippet] |
| Others on the sheet | | 81L-4YJ-M5G, 08D-NTD-PWF, X09-6NG-75G, 1QM-D1X-FFF | "solve the magikoopa rng lock", "Mario Maker Lottery 2026", "256 Bit Encryption", and a TAS-made "Twisted Nutlock". | [web, tracking sheet] |

### 6.3 Analyses of lock strength

- **Psycrow, "Chaos Lock documentation"** (pastebin tX6tr7vV, 2025-12-13, edited through
  2026-08) and its video version. Mechanism: the maker knows the outcome of a jumbled physics
  section for one input; ON/OFF blocks kill specific enemies at a set time. The security
  argument is informal counting ("comparable to the number of atoms in the universe"). It
  records the collision break of Ceave's lock and that weaker locks fall to cheese. It links a
  community simulator, jankmaker.com by Geitje [web].
- **Wyrm's write-up** lists four weaknesses of chaos locks: low entropy, uneven output
  distribution, small codes, and information lost before it reaches the output [web]. These
  match what this repo found in N7Q-04Y-GSF.
- **Ceave's videos**, including the one read here, count input and output spaces (162
  input bits, about 72 output bits for N7Q) and assume brute force is the only attack
  [transcript].
- **This repo** [repo]: N7Q-04Y-GSF's generator starts from a fixed state, each Magikoopa has
  very little state, some of it moves slowly enough to steer, and the success test is low in
  entropy. Random patterns put 0.80 Magikoopas in kill position on average; the first tree
  search was calibrated at thousands of core-years; a two-stage steering search is in progress
  in another session.
- **Vice (2019)** on the first wave of "cryptography" levels [web].

**No level described as a hash, a one-way function or a proof of work was found.** The
vocabulary in use is "encryption", "combination lock" and "collision". Every existing lock
either stores the code in the level (readable from the file) or relies on unanalysed chaotic
dynamics with a small or biased output. A lock that evaluates a published, analysed primitive
would be new as far as this search could tell; absence from a quota-limited search is weak
evidence.

### 6.4 Complexity theory

- **"You Can't Solve These Super Mario Bros. Levels: Undecidable Mario Games"**, MIT Hardness
  Group, FUN 2024, arXiv 2405.10546. All four classic styles of SMM1 and SMM2 and the SM3DW
  style are RE-complete, given arbitrarily many enemies and no (or exponential) timer; the
  constructions fit the standard screen. Open problem stated there: whether a universal counter
  machine fits in the real level size [web].
- **"PSPACE-Hard 2D Super Mario Games: Thirteen Doors"**, same group, arXiv 2404.10380: all
  SMM and SMM2 styles are PSPACE-hard with unbounded level size [web].
- **"Super Mario Bros. is Harder/Easier than We Thought"**, Demaine, Viglietta, Williams, FUN
  2016: PSPACE-complete in general; polynomial with a constant-size screen and an engine that
  forgets what is off-screen [web].

What these do and do not say [inference]: they show the mechanics are rich enough for general
computation when limits are lifted. A real course is a finite machine with the limits of
section 5, and worst-case hardness of a problem family says nothing about whether one fixed
level is hard to open. A lock needs average-case hardness of one fixed function, which is what
a cryptographic primitive provides and a hardness reduction does not.

---

## Sources

Local:

- `AGENTS.md` and the tools it describes ([repo]).
- `stage0_findings.md` in this folder ([code]): the switch-state object and the addresses.
  Note that the addresses in the clone's Rust comments are a mix of v1.0.0 and v3.0.3 offsets.
- The transcript of a video by Ceave Gaming ([transcript], not in this repo),
  https://www.youtube.com/watch?v=ZmaaBkER7Ik (title and channel confirmed; posted about
  2026-11-09 [snippet]).
- `courses/N7Q-04Y-GSF/course_data.decrypted.bin` and `level_info.json` ([file]).
- `reference/smm2recomp` at ec42cef: `docs/formats/smm2-course.md` ([recomp-doc]);
  `core/crates/sim/src/world.rs`, `track.rs`, `actors.rs`, `core/crates/editor/src/rules.rs`,
  `DECISIONS.md`, `recomp/games/smm2/mods/relax.py` ([recomp-sim]).

Web (opened by sub-agents unless marked):

- MIT Hardness Group, undecidability: https://arxiv.org/abs/2405.10546
- MIT Hardness Group, Thirteen Doors: https://arxiv.org/abs/2404.10380
- Demaine, Viglietta, Williams 2016: https://erikdemaine.org/papers/Mario_FUN2016/
- MarioWiki: https://www.mariowiki.com/ON/OFF_Switch , https://www.mariowiki.com/P_Switch ,
  https://www.mariowiki.com/List_of_Super_Mario_Maker_2_glitches ,
  https://www.mariowiki.com/Time_Limit ,
  https://www.mariowiki.com/Super_Mario_Maker_2_update_history
- Community tracker (Black60Dragon):
  https://docs.google.com/document/d/19ArzhImjYyQw3G7RtmNomsfWWzDYYuEi491HmBCo4tQ
- Multiplayer docs:
  https://docs.google.com/document/d/1I4jMYEdHiVpmA0W4svEGnBsZ85VwOOpiIFaneuMkvRQ ,
  https://docs.google.com/document/d/1_UPHmcez5R4Qv0ZAMVRbWwYy1JjCRyeeJ0XtpROPI6Y
- Part limits (Japanese strategy site): https://kamigame.jp/マリオメーカー2/攻略ガイド/パーツ.html
- Course format: https://github.com/0Liam/smm2-documentation ,
  https://huggingface.co/datasets/TheGreatRambler/mm2_level/blob/main/level.ksy
- OatmealDome on online lag: https://oatmealdome.me/blog/what-causes-lag-in-super-mario-maker-2s-online/
- Psycrow's paste: https://pastebin.com/tX6tr7vV ; video: https://youtu.be/a11lN3csz-w
- Wyrm's write-up: https://docs.google.com/document/d/1y2LZZ75bZ7VFxXaPqmv0Qj7I_KoveBaYXt2VK0dPHss
- Thunderbird's tracking sheet: https://docs.google.com/spreadsheets/d/1peK2K2YJ1YSbbvYt7aexBwQ4UKxNHwhxrGbXvjmWlt8
- Community simulator: https://jankmaker.com
- Vice 2019: https://www.vice.com/en/article/mario-maker-2-creators-are-using-cryptography-to-make-impossible-levels
- Kotaku 2019 on randomness: https://kotaku.com/mario-maker-2-player-finds-useful-trick-for-making-rand-1836191529
- comex on Magikoopa randomness: https://twitter.com/comex/status/1150631463034900481
- TGRCode: https://tgrcode.com/mm2/docs/ , https://tgrcode.com/posts/mario_maker_2_ninjis ,
  https://tgrcode.com/mm2/level_info/N7Q04YGSF ; viewer https://smm2.wizul.us/smm2/course/N7Q-04Y-GSF
- Calculators: https://kotaku.com/someone-created-a-working-calculator-using-mario-maker-1757806214 ,
  https://hackaday.com/2016/02/10/calculator-built-in-super-mario-level-mamma-mia ,
  https://www.siliconera.com/super-mario-maker-level-makes-math-fun/ ,
  https://fossbytes.com/a-superfan-has-just-created-a-working-calculator-in-mario-maker/ ,
  https://www.nintendolife.com/news/2019/08/this_fully-functioning_calculator_course_in_super_mario_maker_2_is_utter_genius ,
  https://www.svg.com/161439/this-insane-mario-maker-2-level-is-a-functioning-calculator/ ,
  https://shacknews.com/article/93045/this-super-mario-maker-fan-made-a-working-calculator-in-game ,
  https://www.slashgear.com/super-mario-maker-user-creates-a-computer-in-game-03425335
- Combination lock: https://gameinformer.com/gamer-culture/2019/08/16/fan-creates-super-mario-maker-2-course-with-lower-chance-of-success-than
- Team 0%: https://en.wikipedia.org/wiki/Team_0%25 ; PangaeaPanga: https://en.wikipedia.org/wiki/PangaeaPanga
- Lucky Draw: https://bleedingcool.com/games/someone-finally-beat-the-super-mario-maker-lucky-draw-level/
- TAS-nx: https://github.com/hamhub7/TAS-nx ; smm2recomp: https://github.com/smm2recomp/smm2recomp
- SMM2 logic-gate tutorial (title only): https://www.youtube.com/watch?v=AN99oOTvcZA
