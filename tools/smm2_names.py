"""Names for the numbers in course files and run logs. Import: OBJ (course object id -> name), PROF (actor profile id
in the game, v3.0.3 -> name), obj(id), prof(id).

One entry per course object: "<object id> <name> = <profile ids>" (several where the game styles differ; none for things
that are not actors, such as ground). The object names are this repo's. The profile numbers are the game's own, but this
list of them was not worked out here: it comes from Geitje's smm2-sim (README.md, Credits). Only the ten in PROF.update
below were added from this repo's runs. The numbers met in those runs are confirmed (each run's log.txt lists the profiles it
saw); a number not met yet is worth a look at the screen before anything rests on it.
"""
_T = """
0 Goomba = 95 97 99; 1 Koopa = 105; 2 Piranha Plant = 117 119 121; 3 Hammer Bro = 129 130; 4 brick block = 43;
5 ? block = 42; 6 hard block = 40; 7 ground; 8 coin; 9 pipe; 10 spring = 48; 11 lift = 8; 12 Thwomp = 58;
13 Bill Blaster = 62; 14 mushroom platform; 15 Bob-omb = 136; 16 semisolid platform; 17 bridge; 18 P-switch = 49;
19 POW block = 50; 20 Super Mushroom = 242; 21 donut block = 37; 22 cloud block = 41; 23 note block = 36;
24 fire bar = 21; 25 Spiny = 138; 26 goal ground; 27 goal pole = 4 5 6; 28 Buzzy Beetle = 56; 29 hidden block = 44;
30 Lakitu = 140; 31 Lakitu's cloud = 291; 32 Banzai Bill = 141; 33 1-Up Mushroom = 245; 34 Fire Flower = 243;
35 Super Star = 244; 36 lava lift = 12; 37 start ground; 38 start sign = 299; 39 Magikoopa = 145; 40 Spike Top = 71;
41 Boo = 147; 42 Clown Car = 80; 43 spikes; 44 style power-up = 247 248 249 250 253; 45 Goomba in a shoe = 91 267;
46 Dry Bones = 160; 47 cannon = 63; 48 Blooper = 171 173; 49 castle bridge; 50 Hop-Chops = 54; 51 Skipsqueak = 156;
52 Wiggler = 175; 53 conveyor belt; 54 burner = 22; 55 door = 266; 56 Cheep Cheep = 181; 57 Muncher = 67;
58 Rocky Wrench = 65; 59 track; 60 Lava Bubble = 185; 61 Chain Chomp = 187; 62 Bowser = 195 197 199 201 203;
63 ice block = 38; 64 vine = 45; 65 Stingby = 154; 66 arrow sign = 301; 67 one-way wall = 23; 68 grinder = 240;
69 player; 70 10/30/50 coin = 76; 71 half-collision platform; 72 Koopa Troopa Car = 81; 73 Toad (rescue) = 84;
74 Spike / Spike Ball = 163 165; 75 stone = 52; 76 twister = 79; 77 Boom Boom = 207 209 211; 78 Pokey = 177;
79 P block (dotted); 80 dash block = 33; 81 SMB2 Mushroom / extra power-up = 256 257 258 259 260; 82 bumper = 241;
83 skewer = 46; 84 snake block = 17; 85 track block = 20; 86 Charvaargh = 32; 87 gentle slope; 88 steep slope;
89 autoscroll camera; 90 checkpoint flag = 302; 91 seesaw = 24; 92 pink coin; 93 clear pipe; 94 sloped conveyor;
95 key = 25; 96 Ant Trooper = 189; 97 warp box = 16; 98 Bowser Jr. = 205; 99 ON/OFF switch; 100 dotted-line block;
101 water or lava level; 102 Monty Mole = 134; 103 Fish Bone = 237; 104 Angry Sun / Moon = 29; 105 swinging claw = 28;
106 bell tree = 27; 107 Piranha Creeper = 31; 108 blinking block; 109 sound effect; 110 spike block;
111 Mechakoopa = 231; 112 crate = 53; 113 mushroom trampoline = 13; 114 Porcupuffer = 179; 115 Toadette (goal) = 85;
116 Super Hammer = 251; 117 Bully = 193; 118 icicle = 47; 119 ! block = 19; 120 Lemmy = 223; 121 Morton = 225;
122 Larry = 217; 123 Wendy = 221; 124 Iggy = 219; 125 Roy = 227; 126 Ludwig = 229; 127 cannon box = 262;
128 propeller box = 261; 129 Goomba mask = 263; 130 Bullet Bill mask = 265; 131 red POW box = 264;
132 ON/OFF trampoline = 14
"""
OBJ = {}; PROF = {}
for _e in _T.replace('\n', ' ').split(';'):
    _l, _, _p = _e.partition(' = '); _i, _n = _l.strip().split(' ', 1); OBJ[int(_i)] = _n
    for _q in _p.split(): PROF[int(_q)] = _n
# seen in this repo's runs: other forms of an object, or things that are not course objects
PROF.update({15: 'ON/OFF switch', 68: 'Muncher on a track', 70: 'spring on a track', 75: 'loose coin', 83: 'Mario', 101: 'Goomba',
             137: 'big Bob-omb', 162: 'Dry Bones', 275: 'Magikoopa magic', 285: "Koopaling's magic"})
def obj(i): return OBJ.get(i, 'nothing' if i < 0 else f'object {i}')
def prof(i): return PROF.get(i, f'profile {i}')
