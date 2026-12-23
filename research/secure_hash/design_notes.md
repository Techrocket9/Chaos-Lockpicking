# A hash-based lock in SMM2: first-pass feasibility

Written 2026-11-11 and revised the same day after stage 0 (`stage0_findings.md`) and the
local-logic runs (`local_logic_findings.md`): the summary, section 5.2a, section 7 and the
shortlist carry the revisions; section 5.2 is kept as first written because 5.2a builds on it.
Revised again on 2026-11-12 after the compound-mechanics runs (`compound_mechanics.md`): the
summary, the new section 5.2b, section 7, section 8 and the note above the shortlist carry that.
Reads on from `survey.md` (mechanisms, limits, sources); the
plan to test all this is in `simulator_plan.md`. No machine has been built or simulated; single
mechanisms have been run in the game, one short test course each.
Every game figure is taken from the survey or the stage 0 note with its confidence, and every
cost model in sections 4 to 6 is my own abstraction, marked as such.

## Summary

- "Uncrackable" can only mean: finding an input that clears the level is as hard as inverting a
  well-studied function, and the input has enough entropy. The attacker has the level file, an
  exact simulator and offline compute. Nothing about the game hides anything.
- SHA-256 and Keccak-f[1600] are out of reach: short by a factor of 30 to 100 on time and 6 to
  16 on state.
- Three budgets bind: about 30,000 frames, about 100 loaded entities, and one global bit. The
  best-fitting real primitive is the **Simon** block cipher used in key-recovery mode, because
  it needs only AND, XOR and fixed rotations, has a linear key schedule, and has the fewest
  operations per bit of security.
- **Stage 0 result (same day, read from the v3.0.3 code and then confirmed in a game run): the
  global ON/OFF bit can change at most once every 15 frames, and hits in between are discarded.** That
  is at most 2,000 toggles in a level. The machine first ranked here, which spends a toggle on
  every XOR and AND, therefore cannot run any real cipher: the smallest needs about 9,900
  toggles. Section 5.2a replaces the step-time analysis of section 5.2.
- If the global bit is spent only on ANDs, one toggle each, Simon32/64 with two blocks (64
  bits) needs 1,024 toggles and fits. Its 4,900 XORs and all its memory traffic would then have
  to be done by a second, local kind of logic that copies and XORs tokens without the global
  bit.
- **Local logic was then tested in five short runs (`local_logic_findings.md`): it exists and
  it is slow.** Walkers bounce off each other, shells destroy each other and destroy walkers,
  and a loaded Bill Blaster restores a destroyed shell on a 190-frame clock. One gate manages
  about 130 to 250 operations per attempt; the 64-bit cipher needs about 9,000, so 40 to 70
  gates in parallel inside one screen and about 100 entities. That is at or past the limits.
- 96 bits (1,728 ANDs) is at the very edge of the toggle cap; 128 bits with Simon (2,816) is
  over it.
- **Compound mechanics were then tested in about 80 short runs (`compound_mechanics.md`,
  section 5.2b here).** A stored bit (a lying shell or a pacing red Koopa) can be read without
  being used up: a walker set down beside it is turned back and leaves by one end, or crosses
  and leaves by the other. A set bit reverses the walker whichever way it came, so one walker
  passing several stored bits works out their XOR. A red Koopa used as the walker becomes the
  new stored bit when it is set down on a plain platform. One shell clears a word, one toggle
  moves a word, and belts move things five times faster than walking. **A column of five such
  cells computed one output bit of a Simon round, (a AND b) XOR c XOR d XOR k, correctly for
  all 32 inputs.**
- That changes which budgets bind. A Simon round bit is one walker pass over five stored bits,
  with no copies and no toggle per gate, so the toggle cap stops mattering (a few per round).
  What binds instead is the size and speed of that pass, as measured: about 230 tiles and 900
  to 1,280 frames for one bit. About 30 by 27 tiles stay live, which is three columns, and the
  clock allows about 23 passes down each. A round of Simon32/64 needs thirty-two columns' worth
  (sixteen state bits and sixteen key bits, each from its own five stored bits).
- So the honest position: an uncrackable lock is not achievable, and neither is a small one
  with what has been built. One output bit of a real cipher round runs in the game. A whole
  round does not fit, even for the 16-bit toy (about 224 passes needed with different bits each
  time, about 70 available with the same bits). Before the five-cell run I had written that
  the toy fitted easily and one 32-bit block was close; both rested on a three-tile cell, which
  the game does not allow with this way of entering a cell. What would change it: a way to
  step a row of stored bits along by one place, a much smaller cell, or a faster probe.

## 1. What "uncrackable" can and cannot mean

The attacker's position, taken as given:

- They have the course file. This repo decrypts and parses courses already.
- They have an exact simulator. This repo's lean simulator matches the real game draw for draw
  for one lock and runs tens of millions of steps per second per core. Assume the same for any
  lock we build, since we will write that simulator ourselves and the level is public.
- They have as much offline compute as they care to pay for.
- They may use any input the game accepts, not just the intended one, and any glitch.

What follows:

1. The level is a public function F from input sequences to {clear, no clear}. Security is the
   cost of finding any input with F = clear. Nothing else.
2. That cost is at most 2^k for k bits of input entropy, and at most the cost of inverting the
   function. Security in bits = min(input entropy, preimage resistance of the function as
   used). A 256-bit hash fed 40 bits of input gives 40 bits.
3. The maker's side is easy: choose the input at random, compute the output off-line, bake the
   expected output into the level as the comparison pattern. No trapdoor is needed. The maker
   must then enter that input exactly, once, to pass the clear check.
4. Partial progress must not exist. The check has to compare at least as many bits as the
   security level, all-or-nothing. A check that passes on 15 of 16 loosely constrained
   positions is the weakness of the lock studied in this repo.
5. Counting inputs and outputs is not a security argument. Today's chaos locks argue from the
   size of the input and output spaces (survey 6.3). One was broken by finding a second input
   that works. Size is necessary; the hardness has to come from the function.

What a cryptographic claim does **not** cover:

- **Cheese.** Any unmodelled way to the goal: a clip, a damage boost, an entity-limit trick, a
  version difference. Most lock levels on the community's sheet fell this way (survey 2.3).
  The function can be perfect and the level still open.
- **Faults.** If the player can disturb the machine while it computes, it no longer computes
  the cipher. Ciphers with skipped steps or a stuck key are often trivially breakable. The
  input must be confined to a window and the machine sealed from Mario afterwards.
- **Leaks of the input.** The listing publishes the maker's clear-check time in milliseconds
  and the attempt count (survey 3). Run length must not depend on the secret. Whether Nintendo
  stores an input replay of the clear check is unknown; if it does and it becomes readable, the
  lock is open.
- **The maker.** A secret that is not random, or is reused, or is shown on stream, is not a
  secret.
- **Quantum search.** Grover's algorithm halves the exponent in principle. For a claim that is
  meant to last centuries, a 128-bit key is 64 bits against a large quantum computer.

Scale of work, for orientation:

| Work | What it means in practice |
|---|---|
| 2^40 | Minutes to hours on one machine with a lean simulator. |
| 2^64 | Done in public: the SHA-1 collision of 2017 cost about 2^63 SHA-1 computations. For a small cipher, weeks on rented GPUs. Not secure against anyone who cares. |
| 2^80 | Beyond individuals and academics; within reach of purpose-built hardware. The Bitcoin network ran at about 10^21 hashes per second in November 2026 (979 EH/s, 7-day average), which is 2^80 double-SHA-256 hashes roughly every 20 minutes. That hardware only computes SHA-256, but it shows what the scale costs. |
| 2^112 to 2^128 | The standard for "nobody, classically, ever". This is what "uncrackable" should mean. |

## 2. How to turn a primitive into a lock

Let s be the target security in bits, k the input bits, n the output bits compared.

**(a) Hash of the input (sponge or Merkle-Damgard).** Needs k >= s and n >= s. A sponge with
rate r and capacity c has generic preimage resistance min(n, c, max(n - r, c/2)) bits (the
bound as given in the PHOTON paper), so its state b = r + c has to be about 2s or more unless
the rate is tiny. SHA-256 and SHA-3 are this shape at s = 256.

**(b) One call of a permutation, input in part of the state, part of the output compared.**
The input fills k bits of a b-bit state, the rest is constant; n output bits are compared and
the other b - n are never revealed. Generic attacks: guess the input (2^k); match the output by
chance (2^n); guess the hidden output bits and run the permutation backwards (2^(b-n), or
2^(b-k) when there are many solutions). Security = min(k, n, b - n, b - k), best at
k = n = b/2. Keccak-f[200] gives at most 100 bits this way, Ascon's 320-bit permutation 160.
Comparing the whole output would be fatal: the attacker inverts the permutation and reads the
input.

**(c) Block cipher with the input as the key.** The level encrypts t fixed public blocks under
the player's key and compares all t*n ciphertext bits. Opening the lock is key recovery from t
known plaintexts. Security = min(k, t*n), assuming no attack on the full cipher beats
exhaustive search with so little data, which is the standard claim for a modern cipher. Nothing
needs to stay hidden, because a block cipher cannot be run backwards without the key.

**(d) Stream cipher with the input as the key.** Fixed public IV; compare the first n keystream
bits. Same argument as (c): this is the cipher's own key-recovery claim.

Modes (c) and (d) are the best fit: the whole output can be compared, the claim is the
primitive's headline security claim, and lightweight ciphers are much smaller than lightweight
hashes. In every mode the machine has to hold about 2s bits at once: the input (or key) and a
working state of the same size.

## 3. What the primitives cost

Two-input gate counts. AND is the non-linear cost; "state" is what has to be held at once.

| Primitive | Rounds | AND | XOR | State (bits) | Security as a lock | Status of the figures |
|---|---|---|---|---|---|---|
| SHA-256, one block | 64 | 22,573 | 110,644 | 768 to 1,024 | 256 (128 for collisions, irrelevant here) | Bristol-fashion circuit table, confirmed |
| Keccak-f[1600] (SHA-3) | 24 | 38,400 | 115,200 | 1,600 | 256 as SHA3-256 | Same table, confirmed |
| Keccak-f[800] | 22 | 17,600 | 52,800 | 800 | up to 256 in mode (a), 400 in (b) | b AND and 3b XOR per round, scaled from the row above |
| Keccak-f[400] | 20 | 8,000 | 24,000 | 400 | up to 200 in mode (b) | Scaled |
| Keccak-f[200] | 18 | 3,600 | 10,800 | 200 | up to 100 in mode (b) | Scaled |
| Ascon permutation, 12 rounds | 12 | 3,840 | about 16,100 | 320 | 128 (160 in mode (b)) | My count from the S-box and linear layer |
| Simon32/64, 2 blocks | 32 | 1,024 | about 4,900 | 128 | 64 | Rounds confirmed; gate counts are mine, from the round function |
| Simon48/96, 2 blocks | 36 | 1,728 | about 8,300 | 192 | 96 | Same |
| Simon64/128, 2 blocks | 44 | 2,816 | about 13,600 | 256 | 128 | Same |
| Simon128/128, 1 block | 68 | 4,352 | about 25,700 | 256 | 128 | Same |
| Speck32/64, 2 blocks | 22 | about 1,040 | about 6,200 | 128 (+ carries) | 64 | One AND and about six XOR per bit per round (full adder, key, second word) |
| Speck64/128, 2 blocks | 27 | about 2,560 | about 15,400 | 256 | 128 | Same |
| KATAN32, 2 blocks | 254 | 1,524 | about 5,600 | 144 | 64 (80-bit key, 64 bits compared) | My count |
| Trivium, 80 output bits | 1,152 + 80 clocks | about 3,700 | about 13,500 | 288 | 80 | 3 AND and 11 XOR per clock |
| Grain-128a, 128 output bits | 256 + 128 clocks | about 7,700 | about 13,000 | 256 | 128 | My count of the feedback functions (20 two-input ANDs per clock) |
| PRESENT-80, 2 blocks | 31 | about 4,000 | more | 208 | 80 | Rough: four ANDs per S-box |
| SPONGENT-88, one call | 45 | about 4,000 | more | 88 | 44 in mode (b) | Rough. As a sponge hash it needs ten or more calls. |

Reference points from hardware, as published (gate equivalents, smallest serial core, clock
cycles where given):

| Core | GE | Cycles |
|---|---|---|
| SHA-256 | 10,868 | 1,128 per block |
| Keccak-f[400] / Keccak-f[200] | 5,090 / 2,520 | 1,000 / 900 |
| Trivium / Grain-128a | 2,599 / about 2,150 | one bit per cycle |
| u-Quark (136-bit state, preimage 128) | 1,379 | 544 |
| PRESENT-80 serial / TWINE-80 serial | 1,075 / 1,011 | 563 / 393 |
| PHOTON-80/20/16 (100-bit state, preimage 64) | 865 | 708 |
| SPONGENT-88 (88-bit state, preimage 80) | 738 | 990 |
| Simon128/128 / 64/128 / 48/96 / 32/64, bit-serial | 1,234 / 958 / 739 / 523 | (rounds + 2) x word size per block |
| Speck128/128 / 64/128 / 48/96 / 32/64, bit-serial | 1,280 / 996 / 794 / 580 | |

Simon is the smallest at every size, and most of a bit-serial core is its flip-flops. The
lesson carries over: **in a serial design the logic is tiny and the memory is the cost.**

Reduced rounds. Cutting rounds is the obvious way to save time and the usual way to lose
security. The published margins: the best attacks on Simon32/64 reach 23 or 24 of 32 rounds
and on Simon48/96 25 of 36, all needing far more data than a lock gives out; in the Keccak
team's open contest, preimages have been found for 2 rounds at width 200, 4 at width 400, 5 at
width 800 and 4 at width 1600. Those numbers describe the attacks people have published, not a
safe place to stop: a lock with a handful of known plaintexts invites algebraic and SAT
attacks at low round counts. Treat any round reduction as unanalysed.

## 4. What SMM2 offers

From `survey.md`, with its confidence levels:

| Budget | Value | Comment |
|---|---|---|
| Time | 30,000 frames at most | 500 s timer, assuming 60 updates per count. Input entry comes out of this. |
| Compute time left | About 21,000 to 25,000 frames by hand; about 28,000 with scripted input | Hand entry at one bit per 60 frames costs 3,840 frames for 64 bits and 7,680 for 128, plus the walk in and out. |
| Space where actors run | The 24 x 13.5 view plus a margin of a few tiles; the full 27 rows in a horizontal area | On the order of 1,000 tiles. The rest of the 240 x 27 area holds only tiles and track riders unless the camera moves. |
| Live tokens | About 100 loaded entities; 100 placed "enemies and gizmos" per area including switches | The tightest budget. Which carriers count is not established. |
| Cheap parts | 2,000 blocks, 4,000 ground tiles, 1,500 track pieces, 100 one-way walls, 200 terrain parts per area | Tiles are write-once state. |
| Global signals | One ON/OFF bit (toggle only), one timed P bit | |
| Demonstrated scale | A 3-bit adder with a display in about two minutes; a one-digit calculator in about 3.5 minutes | On the order of 10 to 100 gate evaluations per level. |

## 5. Architectures

### 5.1 Unrolled: one physical gate per logical gate

Each gate is built once and used once, as in the calculators and the chaos locks.

| Primitive | Gates | Against the budget |
|---|---|---|
| Simon32/64, 2 blocks | about 5,900 | The area has 6,480 tiles in total, so one tile per gate including wiring. One-shot gates consume a token or a tile each: 5,900 against 100 live tokens. |
| Keccak-f[200] | about 18,000 with inverters | No. |
| SHA-256 | about 135,000 | No. |

Unrolling is not viable for anything cryptographic. It is how the existing machines are built,
which is why they stop at a few bits.

### 5.2 Time-multiplexed, bit-serial, on the global bit

One small datapath reused thousands of times, with the state in a recirculating memory. This is
how the smallest hardware ciphers work, and it suits the game for a specific reason: the ON/OFF
bit behaves like the accumulator of a one-bit computer.

- A token that hits a switch does `G ^= bit`. XOR costs nothing extra.
- A token that meets a dotted-line block or Y-junction is routed by G. Routing a token past a
  switch on one branch only gives `G ^= (a AND b)` while keeping the token.
- A carrier token routed by G onto one of two paths writes G into memory.
- Memory is a delay line: tokens circulating in a loop past the datapath, read by "taps" where
  they hit a switch, like the delay-line memories of early computers. A shift-register cipher
  maps onto this directly; its rotations become tap positions.

None of this has been built. It is a design hypothesis that the survey's mechanics appear to
allow, and testing it is the first purpose of the simulator.

**Cost model (mine).** Call one *step* either writing one new state bit or resolving one AND.
All steps share G, so they are serial. A step needs at least one token to travel from one
station to the next and G to settle. Let tau be frames per step.

Reference points for tau: a note-block bounce is 60 frames [repo]; a track rider takes about 21
frames per tile and a walking enemy 32 [recomp-sim]; a kicked shell perhaps 5 frames per tile
[lore]. So tau is at least about 5 and more plausibly 10 to 30.

| Primitive and mode | Security | Steps | State bits | tau needed (frames per step) |
|---|---|---|---|---|
| **Simon32/64, 2 blocks** | 64 | about 2,500 | 128 | **10** |
| KATAN32, 2 blocks | 64 | about 3,050 | 144 | 8 |
| Speck32/64, 2 blocks | 64 | about 4,200 | 128 + carries | 6 |
| **Simon48/96, 2 blocks** | 96 | about 4,200 | 192 | **5.4** |
| Simon64/128, 2 blocks | 128 | about 6,900 | 256 | 3.0 |
| Trivium | 80 | about 7,500 | 288 | 3.2 |
| Grain-128a | 128 | about 8,800 | 256 | 2.4 |
| Keccak-f[200], k = n = 100 | 100 | about 11,500 | 240 | 2.0 |
| Ascon permutation, k = n = 128 | 128 | about 16,000 | 320 | 1.3 |
| SHA-256, one block | 256 | about 75,000 | 768+ | 0.3 |
| Keccak-f[1600] | 256 | about 123,000 | 1,600 | 0.2 |

How the step counts were made: Simon has one AND and one write per data bit and one write per
key-schedule bit (the key schedule is linear); two blocks share one key schedule. Speck has a
full adder per bit (sum, carry, one AND) plus a write for the second word, and its key schedule
costs as much as a block. Keccak-f[200] per round: 40 column parities, 200 writes for theta,
200 writes and 200 ANDs for chi. SHA-256 per round: about nine 32-bit additions at three steps
per bit, plus the rotations, Ch and Maj. The counts leave out sequencing, loading the input and
comparing the output, so they are low by perhaps 10 to 20 percent. The tau column divides the
compute time left after hand entry (25,000, 23,000 or 21,000 frames for 64, 96 or 128 input
bits) by the steps.

Why Simon wins under this model:

- It uses only AND, XOR and fixed rotations: no carries, no S-box tables, no bit permutations
  that need random access.
- One AND per state bit per round is about the minimum for a design with real analysis behind
  it.
- The key schedule is linear, so it costs writes but no ANDs.
- Speck has fewer rounds but pays for carries and for a non-linear key schedule.
- Keccak and Ascon are permutations on a wide state; their bit permutations and wide linear
  layers need access to bits far apart, which a delay line makes slow, and the state is larger.

**State against the token cap.** If a 1 is a token and a 0 is an empty slot, M state bits need
about M/2 tokens on average and more at the peaks: roughly 85 for M = 128, 120 for M = 192,
155 for M = 256 (mean plus three and a half standard deviations). The cap is about 100 loaded
entities, and switches and other gizmos count too. Only M = 128 fits, and barely. One token per
bit on two rails is safer mechanically and costs M tokens: only M up to about 90.

**Space.** A delay line of M slots at a pitch of two tiles is 2M tiles of corridor: 256 tiles
for M = 128, against perhaps 500 tiles of usable corridor in the active zone.

So time, tokens and space all give out near the same point: **Simon32/64 with two blocks, 64
bits, no margin**, and only if a 10-frame step and a 128-bit delay line turn out to work.

### 5.2a Stage 0 result: the global bit is rate-limited

Read from the v3.0.3 code (`stage0_findings.md`, section 1) and confirmed in a game run with 20
timed hits (section 7 there): hits 15 or more frames after the last toggle take effect, hits 8
to 14 frames after it do nothing.

- A hit on an ON/OFF switch sets a request flag. The frame update applies at most one request
  per frame, then starts a 15-frame cooldown during which further requests are thrown away.
- So the bit changes at most once per 15 frames: **at most 2,000 toggles in a 500-second
  level, about 1,670 in the 25,000 frames left after entering a 64-bit key by hand.**
- Two hits on the same frame count as one. The schedule could avoid that; it cannot avoid the
  cooldown.

In the machine of 5.2 every XOR tap, every AND (set the bit, route, unset) and every clear is a
toggle slot of 15 frames, whether or not the bit turns out to be 1. That puts tau at 15 frames
per toggle, not per step, and a Simon data bit needs about seven toggles.

| Design on the 5.2 machine | Toggle slots | Frames at 15 each | Against about 25,000 |
|---|---|---|---|
| Simon32/64, two blocks | about 9,900 | about 148,000 | 6 times over |
| Simon32/64, one block (a 32-bit check) | about 6,300 | about 94,000 | 4 times over |
| A 16-bit toy in Simon's shape (8-bit words, 32-bit key, 16 rounds) | about 1,470 | about 22,000 | fits |

So the global bit alone carries a toy, not a cipher. The cap is on toggles, and it is a property
of the engine, not of how fast tokens move.

**The only way to spend the cap better** is one toggle per AND and nothing else. The bit then
acts as a serial wire carrying one operand of each AND (its transitions encode the stream), a
token carrying the other operand is routed by it, and every XOR, copy and write happens locally
without the bit.

| Primitive | ANDs = toggles | Frames at 15 each | XORs left to local logic | Verdict on the toggle cap |
|---|---|---|---|---|
| Simon32/64, 2 blocks (64 bits) | 1,024 | 15,360 | about 4,900 | fits |
| Speck32/64, 2 blocks (64 bits) | about 1,040 | 15,600 | about 6,200 | fits |
| KATAN32, 2 blocks (64 bits) | 1,524 | 22,860 | about 5,600 | fits, little slack |
| Simon48/96, 2 blocks (96 bits) | 1,728 | 25,920 | about 8,300 | over by hand (23,000 frames); fits with scripted input (28,000) |
| Simon64/128, 2 blocks (128 bits) | 2,816 | 42,240 | about 13,600 | over |
| Keccak-f[200] | 3,600 | 54,000 | 10,800 | over |
| Ascon permutation | 3,840 | 57,600 | about 16,100 | over |
| SHA-256 / Keccak-f[1600] | 22,573 / 38,400 | 339,000 / 576,000 | over 110,000 | over by 11 to 19 times |

Ciphers designed to minimise ANDs exist: the LowMC family reaches a 128-bit claim with roughly
520 to 600 ANDs when the attacker has a single known block, which is this setting (figures from
memory of the parameter sets used in the Picnic signature scheme; some of those sets have since
been attacked, so this needs checking before it is relied on). They would fit the toggle cap
easily. They pay for it with dense random linear layers: tens of thousands to over a hundred
thousand XORs, which is far worse for the local logic than Simon's few thousand.

What "local logic" would have to be: a reusable gate that XORs two token streams and a
reusable way to copy a token, both without the global bit, inside about 100 loaded entities and
about 1,000 tiles, for about 5,000 XORs and 1,500 writes in under 25,000 frames.

**Tested the same day (`local_logic_findings.md`, five short game runs).** The interactions
exist and none uses the random generator: walking enemies turn around when they meet; two
sliding shells destroy each other; a shell destroys a walker and carries on; a shell toggles a
switch and bounces back; a Bill Blaster loaded with a shell re-fires on a 190-frame clock once
its last shell is gone; a pipe produces a walker every 180 frames. That is a complete set of
gates. A blocked pipe mouth did not stop the pipe, so that idea is out.

They are slow. Shells move about 1.5 px per frame and walkers 0.5; sources tick every 180 to
190 frames. One physical gate therefore performs about 130 to 250 operations per attempt.
Simon32/64 with two blocks needs about 9,000 local operations (4,900 XORs, about 3,000 copies,
and the ANDs unless they go through the global bit), so 40 to 70 gates would have to run side
by side for the whole attempt inside one screen and about 100 entities. That is at or past the
space and entity limits with no slack.

### 5.2b After the compound-mechanics runs: stored bits and probes

Run on 2026-11-11 and 12, about 80 short test courses (`compound_mechanics.md` has every
result and the run names). The cost model in 5.2a assumed one gate per operation and a copy for
every reuse of a bit. The game offers something cheaper.

What was seen, each in a single cell unless it says otherwise:

- **Read without destroying.** A walker set down on a platform beside a lying shell, or beside a
  red Koopa pacing the platform, is turned back and leaves by the end it came from. With nothing
  stored it crosses and leaves by the far end. The stored thing stays. Three of three walkers
  each way with a Koopa, three of three with a shell.
- **It is the same from both sides.** A set bit reverses the walker, a clear bit lets it pass.
  So a walker's direction after several cells is its starting direction XOR every bit it met.
- **Two cells in a row were run, all four settings of the two bits.** With a catch ledge under
  each end of the upper cell the walkers came out by XOR (8 of 8); with a catch ledge under one
  end only, by AND (10 of 10). Both bits were still there afterwards. A pass through both cells
  took 370 to 450 frames.
- **Five cells in a column were run, all 32 settings of the five bits**: the AND arrangement on
  the first two cells, then three more. Every probe ended where (a AND b) XOR c XOR d XOR k
  said it should. One pass took 900 to 1,280 frames; the column is 11 tiles wide and 22 rows
  tall, about 230 tiles.
- **Write.** A red Koopa turns round at ledges, so one set down on a plain platform stays there:
  it is a stored bit. Used as the probe and carried between cells by belts (which do take it off
  a ledge), its landing place is the write.
- **Clear.** One sliding shell knocks out every walker and lying shell in its lane and keeps
  going.
- **Move a word.** One toggle drops every walker standing on a dotted-line block and reverses
  every ON/OFF belt.
- **Clock.** A shell in a three-tile pit between two ON/OFF switches toggles the state every 25
  frames.
- **Speeds.** Walking 0.5 px per frame, sliding shell 1.48, belts 1.0 and 2.0, and belt speed
  adds to what is on the belt. Nothing advances against a belt.

How Simon maps onto it [run for one output bit; a whole round is inference]. One output bit
of a round is (a AND b) XOR c XOR d XOR k. Two cells placed so that only a turned-back probe
reaches the second give the AND; three more cells give the XORs. So a round bit is **one probe pass over
five stored bits**, where the 5.2a machine needed one toggle, three local XORs and about three
copies.

| | 5.2a machine | Probes and stored bits |
|---|---|---|
| One Simon32/64 block | 512 toggles, about 1,500 XORs, about 1,500 copies | 512 probe passes |
| Key schedule | about 1,800 XORs | 448 probe passes |
| Toggles for two blocks | 1,024 | about 100 to 200 (moving and clearing words) |

The toggle cap no longer binds. Three other things do.

1. **Room.** A walker leaves a ledge only when its whole body is past the edge and lands about
   0.7 tile beyond it, so a cell needs five tiles (landing room either side of the shell), a
   two-tile catch ledge and a wall on each side, and four rows to the next cell: 11 tiles by 4
   rows a stage, about 230 tiles for the five-cell column with its start ledge and bins. About
   30 by 27 tiles stay live around a still Mario (measured: the full height, and about three
   tiles past each side of the screen), so three columns. A round of Simon32/64 needs
   thirty-two.
2. **Time.** One pass took 900 to 1,280 frames. That is about 23 passes down a column in a
   level if each waits for the last. Probes could follow one another more closely, but each
   would read the same five bits unless the stored bits were stepped along between probes, and
   nothing run so far does that.
3. **Storable tokens.** A pipe keeps one red Koopa or one lying shell alive, replaces it about
   50 to 60 frames after a shell knocks it out, and pipes and Bill Blasters did nothing off
   screen. Every bit rewritten during the run needs a pipe of its own
   on the 24 by 13.5 screen. Bits written once, such as a key the player sets by removing
   placed parts, can be placed parts (100 per area).

Channels from walker data to the global state exist but are slow: a bob-omb lit by a burner
toggles a switch beside it about 230 frames later and destroys hard blocks within two tiles;
a big Goomba landing on a P switch sets the P state for 540 frames.

Nothing found combines two data words bit by bit in one event.

### 5.3 Parallel logic without the global bit

Token-on-token interactions (walkers that turn around on meeting, shells that kill walkers) are
local and could run many gates at once. But they are conservative: copying a bit or computing
an AND while keeping both inputs needs a fresh token per gate, so the token count grows with
the gate count. With about 100 live tokens this buys little. Pipes can supply tokens on a clock
and pits can remove them, which makes an unrolled token circuit conceivable, but the area and
the 5.1 gate counts still rule it out. Worth a look in simulation; not a candidate today.

### 5.4 Lookup by geometry

A token can carry several bits in its position or arrival time. A 4-bit S-box could then be 16
chutes of different lengths, with no gates. Nibble-oriented ciphers such as TWINE (36 rounds,
4-bit S-boxes, nibble shuffles) are the natural target: about 650 S-box lookups for two blocks
and the key schedule. The obstacle is the XOR of two nibbles, which is not native in a
position code; replacing it with modular addition gives a different, unanalysed cipher.
Speculative. Listed because a native wide lookup is the only idea here that could beat the
bit-serial step count by a large factor.

### 5.5 Having the player supply the work

The player could enter the whole computation trace and the level could merely check it. This
does not help: checking that each bit follows from earlier bits needs the earlier bits, which
is the same memory, and entry at about one bit per second is far too slow for thousands of
bits.

### 5.6 Native chaos

Physics or the random generator as the mixing function, as in today's chaos locks. Dense and
cheap, but not a real hash: no analysis, small or biased outputs, and a record of falling to
collisions, steering and cheese. Excluded by the goal of this project. The game's generator in
particular is linear, starts from a fixed state, and can only be advanced.

## 6. The input side

- **Bits needed.** k = s at least: 64, 96 or 128 bits, uniformly random.
- **Rate.** About one bit per second by hand on a 60-frame clock (the N7Q-04Y-GSF maker entered
  about 160 bounces in one attempt). 64 bits is about a minute, 128 about two.
- **Channel.** With the accumulator design the natural channel is Mario hitting or not hitting
  an ON/OFF switch in a clocked window, which loads the key register a bit at a time. The
  NSMBU duck trick is not needed, and the level should avoid the NSMBU bounce draw altogether.
  The stage 0 run showed that in NSMBU style Mario draws from the area's generator on every
  update he walks on land and once per jump, so either no generator consumer may share the
  area with him or the input must not involve walking or jumping on land. Other styles are
  untested.
- **Sealing.** The window must be the only time the player can affect the machine. Free timing
  is harmless only if every reachable timing produces a well-defined key; anything else is a
  fault attack.
- **Constant time.** The run length is fixed by the schedule and must not depend on the key,
  because the clear-check time is published.
- **Comparison.** The ciphertext bits come out serially. Each mismatch should set a write-once
  "poisoned" state that closes the exit; s such checks, all of which must pass.
- **The clear check.** The maker has to do all of this once, perfectly, within the timer.

## 7. What security is honestly achievable

Revised after stage 0 (section 5.2a) and after the compound-mechanics runs (section 5.2b).

| Scenario | What fits | Security | Comment |
|---|---|---|---|
| Techniques the community has demonstrated | A few gates' worth of logic | None | Tens of gate evaluations per level. |
| The global bit alone, at 15 frames per toggle | About 1,670 toggles: a 16-bit toy in a real cipher's shape | 16 bits or less | Broken off-line instantly. Worth building only as proof that a cipher structure runs in the game. |
| The global bit for ANDs only, plus 40 to 70 shell and walker gates running in parallel, and 128 bits of live state | Simon32/64, two blocks | 64 bits | Fits the toggle cap with room. The local gates exist singly; that many in one screen is at or past the space and entity limits. Within reach of a funded attacker even if built. |
| Stored bits read by walker probes (section 5.2b), a few toggles per round | One output bit of a Simon round, run in the game for all 32 inputs. Not a round: three columns fit where thirty-two are needed, and about 70 passes where the 16-bit toy needs 224 | None | The mechanism is right and reusable; its size (about 230 tiles a bit) and speed (up to 1,280 frames a pass) are the obstacle. |
| The same with scripted input and 192 bits of state | Simon48/96, two blocks | 96 bits | No slack on the toggle cap; over the entity cap as understood. |
| 128 bits | Simon64/128 is over the toggle cap; an AND-minimal cipher fits it but needs far more XORs | | Not in sight. |
| Full SHA-256 or SHA-3 | | | 22,573 and 38,400 ANDs against a cap of 2,000 toggles. |

Stated plainly: **with what is known today, a genuinely uncrackable (112-bit or better) hash
lock does not fit in a Super Mario Maker 2 course**, and after stage 0, the local-logic runs and
the compound-mechanics runs even a 64-bit lock on a real cipher does not fit. One output bit
of one cipher round has been computed in the game; a round needs thirty-two of those columns
and the live field holds three. If one were built it
would be a different kind of object from every existing lock: its strength would be an
explicit, checkable number resting on public cryptanalysis, and breaking it would mean either
2^64 work or finding a flaw in the level rather than in the function.

## 8. What would change the picture

Each of these is a question the simulator and a few game runs can answer.

1. **A faster local XOR and copy mechanism.** The ones tested work but give only 130 to 250
   operations per gate per attempt (`local_logic_findings.md`). A carrier several times faster,
   or a source with a much shorter clock (other pipe colours are untested), would bring 64 bits
   back into range. Nothing found so far suggests one exists. *After the compound-mechanics
   runs:* reading a stored bit without using it up removes the copies, belts are five times
   faster than walking, and red pipes tick every 60 frames; the limit has moved to walking speed
   inside a cell, live room and storable tokens (section 5.2b). What would help now is a stored
   bit that many probes can reach, or a storable token that a pipe supplies more than one at a
   time.
2. **Which entities count toward the loaded cap.** Winged coins are reported exempt. If some
   carrier is exempt, or the cap is higher than 100 for some class, the state budget moves.
3. **A rewritable tile bit.** State held in tiles is not limited by the entity cap. Only
   write-once tile state is known.
4. **A second independent global signal.** Two control bits would allow two datapaths in
   parallel. The P state is timed and cannot be cleared; SM3DW blinking blocks are a free clock
   but not a controllable bit. None known.
5. **Read-only key in tiles.** If the cipher never updates its key (for example a design whose
   round keys are fixed selections of key bits), the key could sit in write-once tiles written
   during input, halving the live state. This trades Simon for a cipher with a simpler key
   schedule and needs a reader that scans tiles on a schedule.
6. **Scripted input.** A programmable controller frees 3,000 to 7,000 frames. It also changes
   how the community would regard the level.
7. **A moving camera.** Autoscroll lets the active zone sweep the whole area. It helps designs
   that leave results behind in tiles; it does not help a recirculating memory.
8. **Timer.** No way to pause or extend the 500-second timer is known. Checkpoints reset the
   level state, so a computation cannot be continued across a death.

## 9. Ranked shortlist

**Note of 2026-11-12.** The table below is as revised after stage 0. Its "Toggles" and "Also
needs" columns describe the machine of section 5.2a. With the stored bits and probes of
section 5.2b the order does not change, but the reasons do. One output bit of a Simon round
has now been computed in the game by one walker over five stored bits, with no toggle. It took
about 230 tiles and up to 1,280 frames, the live field holds three such columns, and nothing
found moves a word of stored bits along so that one column can serve all of a word's bits. On
those numbers rank 1 (the toy) does not fit as built either: it needs about 224 passes with
different bits each time against about 70 with the same bits. Rank 2 needs 960. Rank 1 on the
global bit alone (section 5.2a) is also unbuilt, and the fastest clock found gives 1,200
toggles a level against the 1,470 it needs. Nothing moves SHA-256 or Keccak into range.

Revised after stage 0. Ranked by how close each comes to fitting. "Toggles" is the number of
changes of the global bit at one per AND (section 5.2a); the cap is about 1,670 after hand
entry of the key and 2,000 in all.

| Rank | Design | Security | Toggles | Live state | Also needs | Verdict |
|---|---|---|---|---|---|---|
| 1 | A 16-bit toy in Simon's shape, run entirely on the ON/OFF bit with delay-line memory | 16 bits or less | about 1,470 (every gate is a toggle) | 48 bits | Nothing beyond the 5.2 machine | The only thing that fits on known mechanics. Proves that a cipher structure runs; no security. The first thing to build if anything is built. |
| 2 | **Simon32/64, key-recovery mode, two blocks** | 64 bits | 1,024 | 128 bits, about 85 tokens at peak | About 9,000 local gate operations (XORs and copies) on shell and walker gates, which means 40 to 70 gates in parallel | Fits the toggle cap. The best real candidate; the local logic it needs exists but its throughput puts this at or past the space and entity limits. |
| 3 | Speck32/64 or KATAN32, two blocks | 64 bits | 1,040 or 1,524 | 128 or 144 bits | The same, with more XORs; Speck also needs carries | No advantage over Simon. |
| 4 | Simon48/96, two blocks | 96 bits | 1,728 | 192 bits | The same, about 8,300 XORs; scripted input; a way past the entity cap | At the edge on every budget. |
| 5 | Nibble cipher by geometric lookup (TWINE-like) | 80 bits if the real cipher can be kept | none | 36 nibble tokens | A native nibble XOR, which is not known | Speculative. The only idea here that does not use the global bit at all, so worth one experiment. |
| 6 | An AND-minimal cipher (LowMC family) | 128 bits claimed | about 520 to 600 | about 260 bits | Tens of thousands of local XORs | Fits the toggle cap; hopeless on XOR volume unless local XOR turns out to be nearly free. |
| 7 | Simon64/128, two blocks | 128 bits | 2,816 | 256 bits | | Over the toggle cap. |
| 8 | Keccak-f[200], one call, 100 bits in and 100 compared | up to 100 bits | 3,600 | 240 bits | Random access to the state | Over the cap. The smallest thing that can honestly be called Keccak. |
| 9 | Trivium, Grain-128a, Ascon | 80 to 128 bits | 3,700 to 7,700 | 256 to 320 bits | | Over the cap. |
| 10 | SHA-256, one block | 256 bits | 22,573 | 768 bits and up | | Not feasible: 11 times the cap. |
| 11 | Keccak-f[1600] (SHA-3) | 256 bits | 38,400 | 1,600 bits | | Not feasible: 19 times the cap. |

Figures to treat with care: the 15-frame cooldown is confirmed, but only on the title screen
and in the NSMBU style; the toggle counts assume one toggle per AND, which no built mechanism
achieves yet; the
token cap is unmeasured; gate counts marked "my count" have not been checked against an
implementation; the LowMC figures are from memory.

## Sources for the cryptographic figures

Opened by a research sub-agent (through a summarising fetch tool) unless marked otherwise.
ePrint PDFs could not be opened, so some figures come from another copy or from a paper that
cites the original; those are marked.

- Bristol-fashion circuits, columns AND / XOR / INV / AND-depth. SHA-256 compression: 22,573 /
  110,644 / 1,856 / 1,607. Keccak-f: 38,400 / 115,200 / 38,486 / 24 (the page does not state
  the width; 38,400 = 24 x 1,600). https://nigelsmart.github.io/MPC-Circuits/
- Simon and Speck round counts and published attacks: the designers' 2015 paper, Table 1,
  https://csrc.nist.gov/csrc/media/events/lightweight-cryptography-workshop-2015/documents/papers/session1-shors-paper.pdf ;
  the 24-round attack on Simon32/64 is from Wikipedia. Bit-serial areas:
  https://nsacyber.github.io/simon-speck/papers/simon-speck-asic-2014.pdf , Table 1.
- Keccak round count 12 + 2l: https://keccak.team/keccak_specs_summary.html . Contest status:
  https://keccak.team/crunchy_contest.html
- SPONGENT: https://link.springer.com/content/pdf/10.1007/978-3-642-23951-9_21.pdf . PHOTON
  and the sponge preimage bound: https://link.springer.com/content/pdf/10.1007/978-3-642-22792-9_13.pdf .
  Quark: https://www.aumasson.jp/quark/quark_full.pdf . PRESENT:
  https://link.springer.com/content/pdf/10.1007/978-3-540-74735-2_31.pdf . TWINE:
  https://link.springer.com/content/pdf/10.1007/978-3-642-35999-6_22.pdf . Grain-128a:
  https://lup.lub.lu.se/search/files/3454246/2296485.pdf
- SHA-256 (Feldhofer and Rechberger), serial PRESENT and Trivium areas: as cited in Bogdanov et
  al., CHES 2008, https://link.springer.com/content/pdf/10.1007/978-3-540-85053-3_18.pdf .
  Keccak-f[200] and [400] (Kavun and Yalcin): as cited in the SPONGENT and PHOTON papers.
- Ascon: NIST SP 800-232, https://nvlpubs.nist.gov/nistpubs/SpecialPublications/NIST.SP.800-232.pdf
  (320-bit state, 12 rounds for hashing, Ascon-Hash256 at 128 bits for preimage and collision).
- Bitcoin hash rate: https://hashrateindex.com/blog/hashrate-index-roundup-november-9-2026/
- From memory, not re-checked: Trivium's 1,152 initialisation steps (also on Wikipedia),
  KATAN's parameters, the round functions used for my gate counts, and the 2^63 cost of the
  2017 SHA-1 collision (Stevens et al.).
