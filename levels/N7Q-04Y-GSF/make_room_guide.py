#!/usr/bin/env python3
"""Build the guide to the blind room on the way to the N7Q-04Y-GSF lock (the sub-area with the hidden top row).

Usage: python3 -I make_room_guide.py <image dir> <out.html>
       e.g. python3 -I make_room_guide.py extracted/guide/img_room extracted/guide/magikoopa-lock-blind-room.html
The image dir holds top.jpg, real.jpg, climb.jpg, s1..s6.jpg, fire_high.jpg, fire_low.jpg (AGENTS.md says how they were
made: screenshots of a run on a diagnostic copy of the course with the sub-area's camera unlocked, and two frames of
the recording). The page is one self-contained file; its look is the hand guide's (CSS taken from make_hand_guide.py).
"""
import base64, os, re, sys

imgdir, out = sys.argv[1:3]
here = os.path.dirname(os.path.abspath(__file__))
CSS = re.search(r"CSS = r'''(.*?)'''", open(os.path.join(here, 'make_hand_guide.py')).read(), re.S).group(1)


def b64(name):
    return 'data:image/jpeg;base64,' + base64.b64encode(open(os.path.join(imgdir, name), 'rb').read()).decode()


def fig(name, alt, cap):
    return f'<figure><img src="{b64(name)}" alt="{alt}"><figcaption>{cap}</figcaption></figure>'


# The annotated screenshot is 1920 x 1080; in it one world pixel is 5 screen pixels, x_px = 5 x, and the top row's
# floor (y = 368) is at pixel row 400. The real camera's top edge is world y = 345, pixel row 515.
def px(x): return 5 * x
FLOOR, SCREEN_TOP = 400, 515
SPOTS = [(8.0, 'A', 'start: against the left edge'), (66.48, 'B', 'after spin 1'), (124.96, 'C', 'after spin 2'),
         (107.53, 'D', 'after the walk back'), (184.0, 'E', 'the slot')]


def arc(x0, x1, h, cls, dash=''):
    a, b = px(x0), px(x1)
    return f'<path class="{cls}" {dash} d="M{a:.0f},{FLOOR - 70} Q{(a + b) / 2:.0f},{FLOOR - 70 - h} {b:.0f},{FLOOR - 70}"/>'


def top_svg():
    s = [f'<svg viewBox="0 0 1920 1080" role="img" aria-label="The top of the room with the camera unlocked: the row of '
         f'blocks Mario walks on, the lift, the door between two columns of spikes, and the five spots named in the steps">',
         '<style>.t{font:600 30px system-ui,sans-serif;fill:#fff;paint-order:stroke;stroke:#1a0f1f;stroke-width:7px}'
         '.sl{font:700 34px system-ui,sans-serif;fill:#1a0f1f}.mv{fill:none;stroke:#d7f24a;stroke-width:6}'
         '.wk{fill:none;stroke:#ff7a3d;stroke-width:6}.ln{stroke:#fff;stroke-width:3;stroke-dasharray:14 10}'
         '.dot{fill:#d7f24a;stroke:#1a0f1f;stroke-width:4}</style>',
         f'<image href="{b64("top.jpg")}" width="1920" height="1080"/>',
         f'<rect x="0" y="0" width="1920" height="{SCREEN_TOP}" fill="#1a0f1f" opacity="0.18"/>',
         f'<line class="ln" x1="0" y1="{SCREEN_TOP}" x2="1920" y2="{SCREEN_TOP}"/>',
         f'<text class="t" x="30" y="{SCREEN_TOP + 44}">top edge of the real screen</text>',
         f'<text class="t" x="30" y="{SCREEN_TOP - 16}">never shown</text>',
         arc(8, 66.48, 150, 'mv'), arc(66.48, 124.96, 150, 'mv'), arc(124.96, 107.53, 40, 'wk'), arc(107.53, 184, 190, 'mv')]
    for x, letter, _ in SPOTS:
        s.append(f'<circle class="dot" cx="{px(x):.0f}" cy="{FLOOR - 70}" r="26"/>'
                 f'<text class="sl" x="{px(x):.0f}" y="{FLOOR - 58}" text-anchor="middle">{letter}</text>')
    for x, y, t, anc in ((300, 150, 'cloud, then six bricks', 'middle'), (680, 150, 'three clouds', 'middle'),
                         (920, 150, 'lift', 'middle'), (1440, 150, 'nine clouds, then a spike at the wall', 'middle'),
                         (150, 285, 'spin', 'middle'), (480, 285, 'spin', 'middle'), (740, 235, 'jump', 'middle'),
                         (585, 372, 'walk back', 'middle'), (670, 610, 'fireball', 'end'),
                         (1060, 585, 'door between two spike columns', 'start'),
                         (1060, 630, '(the left column is behind the fireball)', 'start')):
        s.append(f'<text class="t" x="{x}" y="{y}" text-anchor="{anc}">{t}</text>')
    for x in (300, 680, 920, 1440):
        s.append(f'<line x1="{x}" y1="165" x2="{x}" y2="{FLOOR - 5}" stroke="#fff" stroke-width="2" opacity=".55"/>')
    return '\n'.join(s) + '</svg>'


STEPS = [
    ('s1', 'A. Start', 'On the left cloud, pushed against the edge of the room. This is where the straight-up jump from the upper hidden block puts you.'),
    ('s2', 'C. After two spin jumps', 'Standing on the clouds, 117 px from the wall. Both spins travel exactly 58.48 px.'),
    ('s3', 'D. After the walk back', 'Crouched on the last brick, 17.4 px back to the left. This is the one input that has to be exact.'),
    ('s4', 'On the lift', 'The jump lands on the lift 18 px short of the centre and Mario slides the rest crouched. The lift starts to fall the moment he lands.'),
    ('s5', 'Coming into view', 'On the real screen this is the first you see of Mario since the climb: he arrives from the top edge, already between the spikes.'),
    ('s6', 'E. In the slot', 'Standing in front of the door. Let go of RIGHT, then DOWN, then hold UP.'),
]

html = f'''<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>The blind room before the Magikoopa lock</title><style>{CSS}
.steps{{display:grid;grid-template-columns:repeat(auto-fit,minmax(280px,1fr));gap:1rem;margin:1.5rem 0}}
.steps figure{{margin:0}} .duo{{display:grid;grid-template-columns:1fr 1fr;gap:1rem}} .duo figure{{margin:0}}
ol.do li{{margin:.55rem 0}} svg{{width:100%;height:auto;display:block}} table{{border-collapse:collapse;width:100%;margin:1.2rem 0}} th,td{{text-align:left;padding:.45rem .7rem;border-bottom:1px solid rgba(255,255,255,.18);vertical-align:top}}</style></head><body><main>
<p class="kicker">Magikoopa lock · N7Q-04Y-GSF · getting there</p>
<h1>The blind room</h1>
<p class="deck">The way to the lock runs along the top of a room the camera never shows. This is what is up there, and a way through it that needs one exact input instead of a dozen.</p>

<p>The first pipe drops you into a castle room with fire bars, a row of spikes and a door at the far right with arrows pointing to it. That door is a trap: its other side is over the lava. The real exit is a second door near the top of the screen, boxed in by spikes with a big fireball beside it, and the only way in is from above. The camera in this room is fixed, so from the moment Mario climbs past the top of the screen until he comes back down on a lift, you cannot see him.</p>

<h2>What is up there</h2>
<figure>{top_svg()}<figcaption>The top of the room, rendered by the game itself on a copy of the course with the camera unlocked (the real course never shows anything above the dashed line). Mario is standing at C. The letters are the spots used in the steps below; yellow arcs are jumps, the orange one is a walk.</figcaption></figure>
{fig('real.jpg', 'The same moment on the real course: the top row and Mario are above the top of the screen', 'The same room as the real course shows it, with Mario up on that row. All you get of the upper door is its lower three quarters, the spikes and the fireball at the top edge.')}

<p>The top row is one continuous floor: a cloud block at the left wall, six bricks, three clouds, a three-tile blue lift, nine more clouds, and a spike block against the right wall. The lift falls as soon as Mario touches it. Under its middle tile is the door, standing on a single block, with a column of two spikes on each side. The fireball rides a short track over the left spikes, bobbing up and down once every 1.4 seconds.</p>

<div class="stats"><div class="stat"><b>16 px</b><span>width of the slot between the spike columns</span></div>
<div class="stat"><b>15.8 px</b><span>width of small Mario</span></div>
<div class="stat"><b>0.2 px</b><span>room to spare: a tenth of a pixel off centre, either way, touches a spike</span></div>
<div class="stat"><b>⅓ s</b><span>from touching the lift to reaching the spikes</span></div></div>

<p>That last pair of numbers is the whole problem. In the game I moved Mario sideways on the lift a little at a time: half a pixel left or right of centre and he dies, and so does a fifth of a pixel. You also cannot walk onto the lift and stop in the middle, because it has sunk to the spikes before a walking Mario can stop. He has to arrive on it already almost still, at the right pixel, without being seen.</p>

<h2>The idea: moves that always travel the same distance</h2>
<p>A crouched Mario ignores left and right. So if you hold DOWN first, then hold a direction, nothing moves; and if you then press jump, the direction takes effect from the first instant in the air. Keep DOWN held and he lands crouched and slides to a stop. Nothing in that depends on when you pressed anything, so the move covers the same distance every time. Measured in the game, from a standstill:</p>
<table><tr><th>Hold</th><th>Then press and hold</th><th>Distance</th><th>Takes</th></tr>
<tr><td>DOWN, then RIGHT</td><td>spin (R)</td><td>58.48 px</td><td>1.1 s</td></tr>
<tr><td>DOWN, then RIGHT</td><td>jump (A or B)</td><td>76.48 px</td><td>1.3 s</td></tr></table>
<p>The left edge of the room is an exact starting point (Mario's centre stops 8 px from it), and the slot's centre is 176 px from there. Three spins come to 175.44, which is half a pixel short, and no mix of these moves lands inside the two tenths of a pixel. So one small correction has to be made by timing. The steps below put it where it is cheapest: on solid bricks, a short walk, before anything can hurt you.</p>
<div class="callout"><p>Hold DOWN before the direction, every time. Direction first, even by one sixtieth of a second, and Mario creeps a tenth of a pixel and the count is off.</p></div>

<h2>The climb (you can see this part)</h2>
{fig('climb.jpg', 'Mario standing on the upper hidden block at the left wall, near the top of the screen', 'The two hidden blocks are in the column against the left wall, above the pipe you came out of. Here Mario is standing on the upper one, just below the top of the screen.')}
<ol class="do">
<li>Jump onto the pipe you came out of and walk left until you stop against the wall.</li>
<li>Jump straight up. A hidden block appears above you (a coin sound). Step right, jump, and steer back left to land on it.</li>
<li>Again from against the wall: jump straight up for the second hidden block, step out, jump and land on it. You are now just under the top of the screen.</li>
<li>Walk left into the wall, let go of everything, and do a full jump straight up, holding the jump button. Mario passes up through a cloud block and lands on it, out of sight. He is at A.</li>
</ol>

<h2>The blind part</h2>
<div class="steps">{''.join(f'<figure><img src="{b64(n + ".jpg")}" alt="{t}"><figcaption><strong>{t}.</strong> {c}</figcaption></figure>' for n, t, c in STEPS)}</div>
<ol class="do">
<li><strong>Square up.</strong> Hold LEFT for a moment, then let go. If the jump up was not perfectly flush with the wall, the bricks nudge Mario a tenth of a pixel to the right on the way through, and that is enough to spoil the count.</li>
<li><strong>Spin 1.</strong> Hold DOWN. Add RIGHT. Press and hold R (spin). Count two seconds. Mario is at B.</li>
<li><strong>Spin 2.</strong> Let go of R and press and hold it again, DOWN and RIGHT still held. Count two seconds. Mario is at C.</li>
<li><strong>Let go.</strong> Release RIGHT first, then DOWN, then R. (DOWN first would let him walk.)</li>
<li><strong>The exact one.</strong> Press LEFT and let go 16 sixtieths of a second later: a deliberate tap of just over a quarter of a second (0.27 s). Mario walks 17.4 px back and stops at D. One sixtieth shorter or longer and the last step fails.</li>
<li><strong>Set up the jump.</strong> Hold DOWN, then add RIGHT. Nothing moves. Take your time.</li>
<li><strong>Wait for the fireball.</strong> Watch it bob at the top of the screen. Press and hold A when it is at the bottom of its travel, fully in view. The only bad moment is when it is at the very top, half off the screen.</li>
<li><strong>Ride.</strong> Keep everything held. About a second later the lift brings Mario down into view between the spikes, and he stops in front of the door.</li>
<li><strong>Door.</strong> Release RIGHT first, then DOWN. Hold UP.</li>
</ol>
<div class="duo">{fig('fire_low.jpg', 'The fireball at the bottom of its travel, fully visible', 'Press the last jump about now: fireball low.')}{fig('fire_high.jpg', 'The fireball at the top of its travel, half above the screen', 'Not now: fireball at the top. A jump pressed within about a sixth of a second of this moment is caught by it.')}</div>
<p>If you think the tap in step 4 was off, nothing is lost yet: hold LEFT for three seconds to walk back into the wall, and start again from spin 1. The clock has about two minutes to spare. Past the door, the pipe is two steps to the right; stand on its middle and press DOWN, then press nothing until the first landing on the note block.</p>
<p>An equal alternative for step 4, if it suits your hands better: press LEFT, add DOWN 17 sixtieths later (0.28 s) and keep both held. Mario stops crouched at the same spot, and for step 5 you only swap LEFT for RIGHT.</p>

<h2>What was checked</h2>
<table><tr><th>Check</th><th>Result</th></tr>
<tr><td>The whole route with these inputs at an unhurried pace, real course, no memory edits</td><td>Reaches the lock (Mario stands at 184.01 px in the slot; the centre is 184)</td></tr>
<tr><td>Step 4 one sixtieth short or long (15 or 17 for the tap; 16 or 18 for the LEFT-then-DOWN version)</td><td>Dies on a spike each time</td></tr>
<tr><td>The last jump pressed at 25 different moments over three fireball cycles</td><td>22 reach the door; the 3 that fail are one cycle apart, at the fireball's top</td></tr>
<tr><td>The last jump made from the right-hand side instead (jumping left), 14 moments over one cycle</td><td>All 14 reach the door: the fireball only matters from the left</td></tr>
<tr><td>Mario placed on the lift 0.2 to 4 px off centre</td><td>Dies every time</td></tr></table>

<h2>What I learned</h2>
<ul>
<li><strong>Find the moves that end themselves.</strong> A walk ends when you let go; a crouched jump ends when the floor and friction say so. Only the second kind can be done blind.</li>
<li><strong>Put the one hard input where failing is free.</strong> The timed tap happens on bricks with nothing near. The dangerous step that follows is a single button press with no timing in it.</li>
<li><strong>A lock can sit in front of the lock.</strong> Nobody had to solve the Magikoopas to keep this course at zero clears; most attempts will have ended in this room.</li>
<li><strong>Unlock the camera on a copy, not in your head.</strong> One changed byte in a scratch copy of the course gave a true picture of the hidden row, which a map drawn from the data would only have approximated.</li>
</ul>
<p style="opacity:.75;font-size:.9rem;margin-top:3rem">2026-11-12. Tested in smm2recomp (the game's v3.0.3 code) with scripted button presses; not yet played by a person or on a console. How often a person hits the quarter-second tap exactly is not something these tests can say.</p>
</main></body></html>'''
open(out, 'w').write(html)
print(f'wrote {out}: {len(html) / 1e6:.2f} MB')
