# RRB-LMG-Q4G: the seesaw

The seesaw of the output machine (profile 24, class vtable main+0x2940888, game v3.0.3), worked out on 2026-12-02
from its update function in the binary and from per-update memory dumps of two runs. Marks: *read* (in the binary's
code), *checked* (against the dumps, update by update), *measured* (a number taken from the dumps, not read in the
code), *guess*.

**In short.** The seesaw's dynamic state is two numbers: the angle (+0x844, a 32-bit binary angle) and an angular
speed (+0x840, float). Each update it sums a torque over the actors on its rider list (weight times lever arm),
turns that into an acceleration with a dead zone, a minimum and a top speed, and turns the speed into an angle step.
A replay of this rule in float32 from the dumps reproduces the game **bit for bit on every update of both runs**
(12,230 to 13,950, 1,721 updates each), also when the model carries its own speed and angle forward the whole way
(`seesaw.py <run> free`). What the replay still takes from the dump: which actors are on the rider list, their
positions, and which of them the game counted as "blocked" (below); those come from the collision system and the
other actors, not from the seesaw.

## How it was measured

- Hook `LOCK_MEM_OUT` (recomp/patches/lockhook.c, 2026-12-02): a per-update memory dump in a plain run, in the
  record format of `LOCK_TRIAL_DUMP` (`levels/3V8-C74-BMF/memtrace.py` reads it). `LOCK_MEM_LIST=24:6f0` adds, after
  each seesaw record, a record with the serials of the actors on its rider list (serial | 0x80000000, profile 0xffff).
- Runs (in `extracted/levels/RRB-LMG-Q4G/runs/`, pads cut at 14,000 in `extracted/levels/RRB-LMG-Q4G/pads/`):
  `mem0` (`wait.pad`, zero stars), `mem3` (`three_stars.pad`). Both with `LOCK_MEM_IDS=24,244,162,95`,
  `LOCK_MEM_LEN=0xc30`, `LOCK_MEM_FROM=12200`; the dumps reach 13,952 (the last records are lost at `_exit`). Their
  `trace.bin` is byte-identical to `cell1` and `stars3` over the common length (14,000 updates), so the dump does
  not disturb the run.
- The replay: `.venv/bin/python -I levels/RRB-LMG-Q4G/seesaw.py <run> law|free|table|landings|fields`.

## The object

Read in main+0x13d7d90 (the update, vtable slot +0x48) and main+0x13d9950 (the angle step); field roles checked
against the dumps.

| Offset | What | Here |
|---|---|---|
| +0x230, +0x234 | position = the pivot (px, y up) | (3496, 56) = tile (218.5, 3.5); fixed (not on a track) |
| +0x838 | size (f32) | 15.0 (*measured*; its width in tiles, *guess*) |
| +0x8e0 | top speed (f32) | 0.13333334 (*measured*, constant; where it is set not read) |
| **+0x844** | **angle**, u32 binary angle (2^32 a turn), signed | 0 = level; **positive = left arm down** (counterclockwise, y up) |
| **+0x840** | **speed** (f32): px of chord at radius 8 per update | positive speed makes the angle decrease |
| +0x848 | the angle at the end of the last update | a copy, not independent |
| +0x83c | the acceleration of this update (output only) | |
| +0x84c | the loose torque sum L of this update (output only) | the replay checks against it |
| +0xc18 | "braked this update" flag (cleared each update) | |
| +0xc19, +0x8f0, +0x8f8 | count mode flag and its launch table (100 serials) | never set in these runs |
| +0x830, +0x834 | the seesaw's own move this update (on a track) | 0 |
| +0x6f0 | the rider list (sead list in the collision shape at +0x3f0: node +0x8 next, +0x10 a shape, shape +0x188 its actor) | maintained by the collision system |
| +0x850..+0x8a0, +0x628..+0x654, +0x6c0..+0x6ec, +0x7e8..+0x810 | the arm's end points, rotation and shape data, derived from the angle each update | not state |

So the dynamic state is **2 numbers** (angle, speed). The count mode adds a flag and a table, but it is entered only
with "kind 7" actors on the list (the word at actor +0x358 -> +0x8; *guess*: the player) and never happened here
(+0xc19 stayed 0 in both runs).

## The law (torque mode)

*Read* in main+0x13d7d90, *checked* bit for bit (no liquid here: the factors 0.6 for liquid are left out). Each
update, in this order:

1. **Torque.** For each actor on the rider list (in list order), with (x, y) its position (feet) and (X, Y) the
   pivot, d = max(|(x, y) - (X, Y)|, 8):

       term = sign * w * d * cos(asin(8 / d) - |angle|)      ( = sign * w * (sqrt(d^2 - 64) * cos(angle) + 8 * sin|angle|) )

   sign is -1 when x < X - 8 sin(angle) (left of the pivot's top), else +1. asin is formed with the game's
   arctangent table (main+0x27eed0, 129 entries, linear interpolation) and cos with its 256-row sine table
   (main+0x23385b8), so the replay uses those, not libm. The weight w is the float at (actor +0x358) -> +0x10;
   *measured* (the only fitted numbers; any other value breaks the exact match): **Goomba 2, Dry Bones 1, Super Star
   2**. The lever arm is the distance along the arm, not only the side. An actor of the enemy class gets
   (+0x650 -> +0x1058) added to its y first (*read*); for the Goombas and the Dry Bones it made no difference.
   Two classes (type objects main+0x2853080 and main+0x290f160, not identified) weigh 0.
2. **Loose or blocked.** A term goes to the blocked sum B instead of the loose sum L when the actor is not falling
   (y - previous y at +0x308 >= 0) and a ray from its feet straight down by p meets something other than the seesaw
   and itself (main+0xe2d2e0; p = 0.5 px, or 100 * |speed| up to 2.5 px when that is over 0.5). *Not modelled*: the
   replay infers the blocked set from +0x84c (always one exact split, never two). Seen: the Dry Bones at about
   (215.6, 2.6) while the left arm lies on the steep slope under it at about +26.6 degrees, and Goombas at x 222..226
   at x 223..226 when the right arm is near level or down (the ground from x 225, the slope). In 87 (zero stars) and 98 (three
   stars) of 1,721 updates.
3. **Brake.** With P = B * L: brake when (P > 0 and |L| < 15 and |L| < |B|), or when (P < 0, or (|L| <= 2^-23 and
   B * angle < 0)) and |L| < |B|. A brake sets speed = -0.05 * speed and the acceleration to 0 (so step 5 then multiplies it by 0.95 too). In practice: an arm
   resting on the slope stops dead and stays (12,438..12,489 in `mem0`).
4. **Acceleration.** a = 0 when |L| < 15 (a dead zone); else a = L / (size^2 * 6 * 64) = L / 86,400, raised to
   +-0.0015 when smaller in size. So any |L| from 15 to 129.6 gives the same a = +-0.0015 (only the sign counts); only
   above 129.6 does the size of the torque matter.
5. **Speed.** If |a| > 1e-4: speed = clamp(speed + a, -0.13333334, +0.13333334). Else speed = 0.95 * speed.
6. **Angle** (main+0x13d9950). step = acos(1 - speed^2 / 128) (the angle a chord of length |speed| spans at radius 8,
   about speed / 8 radians; 0.95 degrees at top speed), from the same tables. angle -= step if speed > 0, else
   angle += step. **Clamp at +-45 degrees** (0x20000000): past it the angle is set to the limit and, if it was not
   already there, speed = -speed * (size + 3) * 0.5 / 18 = **-0.5 * speed** (a bounce); at the limit a speed pushing
   outward is zeroed.
7. **Back to level**, only when neither braked nor accelerated (|a| <= 1e-4): if |speed| < 0.00075 and |angle| <=
   0x16c16b (0.125 degrees), speed and angle are set to 0; else the speed gets e = max(0.0025 * min(|angle| / 25
   degrees, 1), 0.001) towards level (speed += e for a positive angle, -= e for a negative; at exactly 0 the speed
   shrinks by e towards 0, the branch for compatibility level >= 4 at main+0x2a692f8 +0x28, taken as yes here).

Everything above is one function of (angle, speed, the riders' positions and weights, the blocked set). Nothing
random is drawn.

## Timing

*Checked*: the seesaw's update of frame t uses the rider list and the riders' positions as they are in the dump of
frame t - 1 (the dump is taken at the player's update; the seesaw's record comes first in the area's actor list;
why exactly t - 1 for every rider was not worked out, only that it fits every update). A star is on the rider list for exactly one update per landing: the update where its vy turns from
negative to 0; the seesaw counts it in the next update. Goombas and the Dry Bones stay on the list while they stand.

## What was seen in the two runs (12,230..13,950)

- Angle -45.0 to +34.4 degrees (zero stars), -45.0 to +34.2 (three stars). The -45 clamp was hit on 5 and 1
  updates; +45 never. Not quantised: 1,549 distinct values in 1,753 updates (repeats only at rest), smallest change
  364 units (8e-6 degrees). The speed reached the top speed on 14 and 1 updates. Strongest period of the angle in
  `mem0` about 335 updates (this short stretch; `stages.py` found 293 over the whole run).
- The Dry-Bones estimate of `stages.py` follows the true angle with the same sign, mean 1.3 and sd 2.2 degrees off
  (worse while the Dry Bones is in the air). Its "-47..0" is the range of that estimate over the full run; in this
  stretch the true angle also goes up to +34 (the left arm resting on the slope at about +26.6).
- Loads: the Dry Bones alone at about 3 tiles left gives L = -48: inside 15..129.6, so a = -0.0015. A Goomba on the
  right arm gives +2 * (its lever arm in px), up to about +210.

## What one star landing does

*Checked* in `mem3` against `mem0` over 12,277..12,520 (before any Goomba differs). A landing puts a term of
-2 * (lever arm) on one update, about -110 to -170 here (the pen is x 212.5..215.5, 3 to 6 tiles left of the
pivot). Its effect on that update's acceleration depends on the other load:

| Other load L | Acceleration without the star | With it | Change |
|---|---|---|---|
| \|L\| < 15 (empty or balanced; 12,278: arm level, at rest) | 0 | (L + term) / 86,400, at least 0.0015 in size; e.g. -0.00192 | -0.0015 to -0.0020 |
| same side, e.g. the Dry Bones alone (-48) | -0.0015 | (-48 + term) / 86,400 | -0.0003 to -0.0010 (12,299: -0.00082) |
| opposite side, 15 < L < \|term\| - 15 (a Goomba on the right arm) | +0.0015 | -0.0015 | **-0.0030** (12,494, 12,514, 12,519, ...) |
| a resting (braked) arm | 0 | one update of -0.0015, then braked again | angle moves about 0.01 degree |

The change in speed then stays (the speed integrates) until a brake, a bounce or the dead zone changes the regime, so
the angle difference grows by about (change / 8) radians every update: three stars made 0.02 degrees by 12,300,
0.8 degrees by 12,520, 4 degrees by 12,560 and 13 degrees by 12,900. The response is not linear in general: the
same landing can change the acceleration by 0.0004 or by 0.003 depending on which regime the other load is in, and
the regimes (dead zone at |L| = 15, the minimum up to 129.6, the brake, the clamp) are thresholds.

## Not settled

- **The blocked test** (the ray main+0xe2d2e0 against the slope and ground under the arm) is not modelled; a
  simulator needs it, with the course collision. It decides when the arm rests (brake) rather than swings.
- **How the seesaw carries its riders**: the collision shape at +0x3f0 (vtable main+0x285c970) gets the new angle each
  update through its slot +0x70 (main+0xe2c2f0); the riders' positions on the turning arm come from the collision
  system and the riders' own updates. Not read. The rider list itself is kept there too.
- The weights are *measured*, not read: the table behind actor +0x358 is in the heap. Where +0x358 and the seesaw's
  top speed are set was not looked at.
- The two weight-0 classes, the count mode's "kind 7" and its launch (rider slot +0x248, strength |speed| +
  (distance + 180) / 188 * 5, *read* but never run here), and the liquid factors are unchecked.
- Only 1,721 updates of each run were checked, with no Goomba on the left arm and no actor on the list during a clamp
  bounce at +45.
