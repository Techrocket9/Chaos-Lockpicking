"""Builds the hand-play guide (one self-contained HTML file) from the ducks string and a folder of JPEGs.
Usage: build_guide.py <ducks file> <image folder> <out.html>"""
import base64, sys

ducks = ''.join(open(sys.argv[1]).read().split())
IMG, OUT = sys.argv[2], sys.argv[3]
assert len(ducks) == 160


def img(name, alt):
    b = base64.b64encode(open(f'{IMG}/{name}.jpg', 'rb').read()).decode()
    return f'<img src="data:image/jpeg;base64,{b}" alt="{alt}">'


def fig(name, alt, cap, cls=''):
    return f'<figure class="{cls}">{img(name, alt)}<figcaption>{cap}</figcaption></figure>'


# the score sheet: 16 rows of 10 landings
rows = []
for r in range(16):
    cells = ''.join(
        f'<td class="{"dn" if ducks[r * 10 + c] == "1" else "up"}"><span class="n">{r * 10 + c + 1}</span>'
        f'<span class="s" aria-label="{"duck" if ducks[r * 10 + c] == "1" else "bounce"}">{"&#9660;" if ducks[r * 10 + c] == "1" else "&#9675;"}</span></td>'
        for c in range(10))
    t = r * 10 + 1
    rows.append(f'<tr><th scope="row">{t}&ndash;{t + 9}<small>{t // 60}:{t % 60:02d}</small></th>{cells}</tr>')
sheet = '<table class="sheet"><tbody>' + ''.join(rows) + '</tbody></table>'

# the same as runs
runs, k = [], 0
while k < 160:
    j = k
    while j < 160 and ducks[j] == ducks[k]: j += 1
    runs.append((ducks[k], j - k)); k = j
runline = ''.join(f'<span class="run {"dn" if d == "1" else "up"}" title="{"hold DOWN for" if d == "1" else "let go for"} {n}">{n}</span>' for d, n in runs)
longest_dn = max(n for d, n in runs if d == '1'); longest_up = max(n for d, n in runs if d == '0')
groups = ' '.join(ducks[i:i + 10] for i in range(0, 160, 10))
n_dn, n_up = ducks.count('1'), ducks.count('0')

CSS = r'''
:root {
  --paper: oklch(14% 0.04 312); --paper-2: oklch(18.5% 0.042 312); --paper-3: oklch(23% 0.045 312);
  --ink: oklch(95% 0.014 315); --ink-2: oklch(87% 0.018 315); --muted: oklch(71% 0.024 315); --rule: oklch(34% 0.05 312);
  --accent: oklch(66% 0.215 40); --accent-2: oklch(88% 0.195 115); --accent-ink: oklch(14% 0.04 312);
  --crt-r: oklch(63% 0.24 25); --crt-g: oklch(80% 0.25 140); --crt-b: oklch(60% 0.24 265); --crt-c: oklch(78% 0.14 200); --shade: oklch(8% 0.02 315);
  --display: "Bungee", "Impact", "Haettenschweiler", "Arial Narrow Bold", sans-serif;
  --body: "Chivo", ui-sans-serif, system-ui, -apple-system, "Helvetica Neue", Arial, sans-serif;
  --figure: "Silkscreen", ui-monospace, "SF Mono", Menlo, Consolas, monospace;
}
* { box-sizing: border-box; }
html { background: var(--paper); color: var(--ink-2); font-family: var(--body); font-size: 18px; line-height: 1.6; -webkit-text-size-adjust: 100%; }
body { margin: 0; }
main { max-width: 46rem; margin: 0 auto; padding: 3.5rem 1.25rem 4rem; }
.kicker { font-weight: 700; font-size: 0.85rem; color: var(--accent-2); margin: 0 0 1rem; }
h1 { font-family: var(--display); font-weight: 400; text-transform: uppercase; color: var(--ink); font-size: clamp(2.3rem, 8.2vw, 4.3rem); line-height: 1.02; margin: 0 0 1.25rem;
  text-shadow: -1.5px 0 0 var(--crt-r), 1.5px 0 0 var(--crt-c); }
.deck { font-size: 1.2rem; line-height: 1.45; color: var(--ink); margin: 0 0 2.5rem; max-width: 38rem; }
h2 { font-weight: 900; letter-spacing: -0.02em; line-height: 1.05; font-size: 1.75rem; color: var(--ink); margin: 3.25rem 0 1rem; }
h3 { font-weight: 900; letter-spacing: -0.02em; line-height: 1.1; font-size: 1.15rem; color: var(--ink); margin: 2rem 0 0.5rem; }
p { margin: 0 0 1.1rem; }
strong { color: var(--ink); font-weight: 700; }
a { color: var(--ink); text-decoration: underline 2px var(--accent-2); text-underline-offset: 3px; }
code { font-family: var(--figure); font-size: 0.88em; background: var(--paper-3); color: var(--ink); padding: 0.08em 0.35em; border-radius: 3px; }
ul, ol { padding-left: 1.3rem; margin: 0 0 1.1rem; } li { margin-bottom: 0.45rem; }
.crt { position: relative; isolation: isolate; }
.crt::after { content: ""; position: absolute; inset: 0; pointer-events: none; border-radius: inherit;
  background-image:
    repeating-linear-gradient(to right, color-mix(in oklab, var(--crt-r) 5%, transparent) 0 1px, color-mix(in oklab, var(--crt-g) 5%, transparent) 1px 2px, color-mix(in oklab, var(--crt-b) 5%, transparent) 2px 3px),
    repeating-linear-gradient(to bottom, transparent 0 2px, color-mix(in oklab, var(--shade) 16%, transparent) 2px 3px); }
.stats { display: grid; grid-template-columns: repeat(4, 1fr); background: var(--paper-2); border: 2px solid var(--rule); border-radius: 4px; margin: 2rem 0 2.5rem; }
.stat { padding: 1.1rem 0.75rem 1rem; text-align: center; border-left: 2px solid var(--rule); }
.stat:first-child { border-left: 0; }
.stat b { display: block; font-family: var(--figure); font-weight: 700; font-size: clamp(1.9rem, 6.5vw, 2.9rem); line-height: 1; font-variant-numeric: tabular-nums; color: var(--accent-2); }
.stat:nth-child(odd) b { color: var(--accent); }
.stat span { display: block; font-size: 0.82rem; font-weight: 700; color: var(--ink-2); margin-top: 0.5rem; line-height: 1.25; }
figure { margin: 1.75rem 0 2rem; }
figure img, figure svg { display: block; width: 100%; height: auto; border: 2px solid var(--rule); border-radius: 4px; background: var(--paper-2); }
figcaption { font-size: 0.86rem; color: var(--muted); margin-top: 0.6rem; line-height: 1.45; }
.pair { display: grid; grid-template-columns: 1fr 1fr; gap: 0.75rem; }
.pair figure { margin: 0; } .pairwrap { margin: 1.75rem 0 2rem; } .pairwrap > figcaption { margin-top: 0.6rem; }
.pair .tag { font-weight: 700; font-size: 0.82rem; margin: 0 0 0.4rem; color: var(--ink); }
.callout { background: var(--accent); color: var(--accent-ink); border-radius: 4px; padding: 1.1rem 1.25rem; margin: 2rem 0; font-weight: 700; line-height: 1.4; box-shadow: 6px 6px 0 var(--accent-2); }
.callout strong { color: var(--accent-ink); font-weight: 900; }
.well { background: var(--paper-2); border: 2px solid var(--rule); border-radius: 4px; padding: 1rem; margin: 1.5rem 0 2rem; }
.legend { display: flex; flex-wrap: wrap; gap: 0.4rem 1.5rem; font-size: 0.88rem; font-weight: 700; color: var(--ink); margin: 0 0 0.9rem; }
.key { display: inline-block; width: 1.5rem; height: 1.5rem; line-height: 1.35rem; text-align: center; border-radius: 3px; vertical-align: middle; margin-right: 0.45rem; font-size: 0.8rem; }
.key.dn, td.dn, .run.dn { background: var(--accent); color: var(--accent-ink); border: 2px solid var(--accent); }
.key.up, td.up, .run.up { background: transparent; color: var(--muted); border: 2px solid var(--rule); }
table.sheet { width: 100%; border-collapse: separate; border-spacing: 3px; table-layout: fixed; }
.sheet th { width: 4.6rem; text-align: left; font-family: var(--figure); font-size: 0.78rem; font-weight: 700; color: var(--ink); white-space: nowrap; padding-right: 0.3rem; line-height: 1.15; }
.sheet th small { display: block; font-family: var(--body); font-weight: 400; font-size: 0.7rem; color: var(--muted); }
.sheet td { position: relative; height: 2.6rem; text-align: center; border-radius: 3px; padding: 0; }
.sheet td .n { position: absolute; top: 1px; left: 4px; font-size: 0.56rem; font-weight: 700; opacity: 0.8; font-variant-numeric: tabular-nums; }
.sheet td .s { font-size: 1.05rem; line-height: 2.6rem; }
.sheet tr:nth-child(5n) td { margin-bottom: 4px; }
.runs { display: flex; flex-wrap: wrap; gap: 4px; margin: 0.4rem 0 0; }
.run { min-width: 2rem; height: 2rem; line-height: calc(2rem - 4px); text-align: center; border-radius: 3px; font-family: var(--figure); font-weight: 700; font-size: 0.95rem; font-variant-numeric: tabular-nums; }
.run.up { color: var(--ink-2); }
.bits { font-family: var(--figure); font-size: 0.8rem; color: var(--muted); word-spacing: 0.35em; line-height: 1.7; margin: 0.9rem 0 0; overflow-wrap: anywhere; }
table.check { width: 100%; border-collapse: collapse; margin: 1.25rem 0 2rem; font-size: 0.93rem; }
.check th, .check td { text-align: left; vertical-align: top; padding: 0.6rem 0.75rem 0.6rem 0; border-top: 1px solid var(--rule); }
.check th { width: 34%; color: var(--ink); font-weight: 700; }
.check .y { color: var(--accent-2); font-weight: 700; } .check .n { color: var(--accent); font-weight: 700; }
footer { margin-top: 3.5rem; padding-top: 1.1rem; border-top: 1px solid var(--rule); font-size: 0.85rem; color: var(--muted); }
svg text { font-family: var(--body); }
@media (max-width: 560px) {
  html { font-size: 16.5px; } .stats { grid-template-columns: repeat(2, 1fr); }
  .stat:nth-child(3) { border-left: 0; } .stat:nth-child(n+3) { border-top: 2px solid var(--rule); }
  .sheet th { width: 3.4rem; font-size: 0.66rem; } .sheet td { height: 2.1rem; } .sheet td .s { line-height: 2.1rem; font-size: 0.9rem; } .sheet td .n { display: none; }
  table.sheet { border-spacing: 2px; } .well { padding: 0.6rem; } .pair { grid-template-columns: 1fr; }
}
'''

SVG = '''<svg viewBox="0 0 600 190" role="img" aria-label="One bounce: sixty updates from landing to landing, with a seven-update window at the landing where DOWN is read">
<rect x="0" y="0" width="600" height="190" fill="none"/>
<text x="30" y="30" fill="#acabaa" font-size="13" font-weight="700" style="fill:var(--ink)">One bounce = one second</text>
<path d="M30 118 Q 165 -18 300 118" fill="none" stroke="var(--muted)" stroke-width="2" stroke-dasharray="4 5"/>
<path d="M300 118 Q 435 -18 570 118" fill="none" stroke="var(--muted)" stroke-width="2" stroke-dasharray="4 5"/>
<rect x="30" y="122" width="540" height="18" fill="var(--paper-3)"/>
<rect x="30" y="122" width="32" height="18" fill="var(--accent)"/>
<rect x="300" y="122" width="32" height="18" fill="var(--accent)"/>
<line x1="30" y1="112" x2="30" y2="150" stroke="var(--ink)" stroke-width="2"/><line x1="300" y1="112" x2="300" y2="150" stroke="var(--ink)" stroke-width="2"/><line x1="570" y1="112" x2="570" y2="150" stroke="var(--ink)" stroke-width="2"/>
<text x="30" y="168" font-size="12" style="fill:var(--ink)">landing</text><text x="300" y="168" font-size="12" text-anchor="middle" style="fill:var(--ink)">next landing</text><text x="570" y="168" font-size="12" text-anchor="end" style="fill:var(--ink)">and the next</text>
<text x="68" y="106" font-size="12" font-weight="700" style="fill:var(--accent)">DOWN is read here</text>
<text x="68" y="184" font-size="12" style="fill:var(--muted)">about a ninth of a second</text>
<text x="196" y="136" font-size="12" text-anchor="middle" style="fill:var(--ink-2)">press or let go any time in here</text>
<text x="452" y="136" font-size="12" text-anchor="middle" style="fill:var(--ink-2)">and here</text>
</svg>'''

html = f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>160 bounces, one password: opening Magikoopa Mania 3 by hand</title>
<style>{CSS}</style></head><body><main>

<p class="kicker">Super Mario Maker 2 &middot; course N7Q-04Y-GSF</p>
<h1>160 bounces, one password</h1>
<p class="deck">Magikoopa Mania 3 was built so that only someone who knows a secret string of ducks can clear it. This is that string, how to enter it with a controller, and what has and has not been checked.</p>

<p>The course shuts Mario in a small flooded cell on top of a note block. He bounces on it once a second, 160 times, and all he can do is duck or not duck as he lands. Next to him sixteen Magikoopas teleport around a grid of blocks. After the last bounce a switch fires, and any Magikoopa standing on one of eleven hidden bob-ombs dies. The goal opens only if fifteen die.</p>
<p>Which Magikoopa ends up where depends on every one of those 160 choices, so the level works like a lock with a 160-bit password. A well-known video about it estimates that guessing the password would take centuries. It turns out the password can be worked out instead, and this page is about entering one by hand.</p>

<div class="stats crt">
  <div class="stat"><b>160</b><span>landings on the note block</span></div>
  <div class="stat"><b>{n_dn}</b><span>with DOWN held</span></div>
  <div class="stat"><b>{n_up}</b><span>with DOWN let go</span></div>
  <div class="stat"><b>15/15</b><span>on the counter at the end</span></div>
</div>

<p>One caution up front. The sequence below was run in the real game code, by a script, on a computer. It has not yet been played by a person, and it has not been run on a Switch. The section on <a href="#checked">what was checked</a> says exactly where that leaves you.</p>

<h2>Getting to the lock</h2>
<p>Nothing you do before the lock changes the password. The lock starts counting when Mario arrives in it, so play the first part however you like and take as many tries as you need. Only the clock matters. The bounces and the walk to the pole take about 170 on the clock, and the scripted run dropped into the lock with 288.</p>
{fig('start', 'The start of the course', 'The start. Take the pipe on the right.')}
<p>The pipe leads to a tall room of spikes and fire bars. Climb it by way of two hidden blocks and a cloud block, then ride the falling lift down between the two columns of spikes to a door near the top. That stretch is played blind (the camera never shows the top of the room) and the landing on the lift has to be exact to a tenth of a pixel; <em>magikoopa-lock-blind-room.html</em>, beside this file, shows what is up there and a way to do it by hand. The recording that goes with this guide shows the whole route.</p>
{fig('firebars', 'The fire-bar room', 'The fire-bar room. The arrows lead to a door on the floor, and that pair of doors is a trap. The door you want is near the top, where Mario is in this picture.')}
<p>Past the right door, a pipe a few steps away drops you into the lock.</p>
{fig('subarea', 'The fire-bar room near the door', 'Through the door: Mario has just come out of it, and the pipe into the lock is right beside him.')}

<h2>The one rule inside</h2>
<p>Go down that last pipe and then <strong>take your thumbs off everything</strong>. Mario comes out, sinks onto the note block by himself and starts to bounce. That first touch is landing number 1, and from there he lands once a second for as long as you never press jump.</p>
{fig('arrival', 'The lock just after arrival', 'The lock just after arrival. Mario is in the cell at the lower left, above the note block. The Magikoopas start along the bottom row; the counter at the top reads 0/15.')}
<p>Each landing is one letter of the password. If <strong>DOWN is held as he lands</strong>, Mario ducks and nothing else happens. If DOWN is up, he bounces normally, and the game quietly uses up one number from its random sequence, which shifts what every Magikoopa does next. That is the whole mechanism.</p>
<figure>{SVG}<figcaption>The game only looks at DOWN during a short window that starts at the landing. For a duck, DOWN must be down at some point in that window; for a normal bounce it must be up for all of it. Everything in between is free, so change your thumb while Mario is in the air.</figcaption></figure>
<div class="pairwrap"><div class="pair">
  <figure><p class="tag">DOWN let go</p>{img('land_up', 'Mario landing on the note block upright')}</figure>
  <figure><p class="tag">DOWN held</p>{img('land_dn', 'Mario landing on the note block ducking')}</figure>
</div><figcaption>The same moment of two landings. You can see which one you entered: upright, or tucked into a duck.</figcaption></div>
<div class="callout">Two buttons end the attempt. <strong>Jump</strong> turns a bounce into a swim stroke and breaks the rhythm for good. <strong>UP</strong> takes the door above the note block, which leads to the goal with the pole still locked. Touch neither until the counter reads 15/15.</div>

<h2>The sequence</h2>
<p>Read it left to right, top to bottom, one cell per landing. A filled cell means DOWN is held as Mario lands; an empty one means it is let go. Through a run of filled cells just keep holding. The longest hold is {longest_dn} landings and the longest rest is {longest_up}.</p>
<div class="well">
  <p class="legend"><span><span class="key dn">&#9660;</span>duck: DOWN held at the landing</span><span><span class="key up">&#9675;</span>bounce: DOWN let go</span></p>
  {sheet}
</div>
<p>Each row is ten landings, which is ten seconds. The small time under the row number is roughly how long Mario has been in the lock when that row starts. Counting in tens, one row at a time, is easier than counting to 160.</p>
<h3>The same thing as counts</h3>
<p>If you would rather count holds than read cells: filled numbers are how many landings in a row to hold DOWN through, outlined numbers how many to stay off it. They alternate, starting with six landings off.</p>
<div class="well"><div class="runs">{runline}</div>
<p class="bits">{groups}</p></div>
<p>The last landing, number 160, is the only one that does not matter. Every other one does. Get landing 159 wrong, for instance, and fourteen die instead of fifteen. There is no way to recover from a slip: a wrong letter changes everything after it, so start the course again.</p>

<h2>What you should see</h2>
<p>For two and a half minutes, nothing useful. The Magikoopas blink in and out all over the grid and the counter stays at zero. Nothing on screen tells you whether the attempt is going well, and nothing will until the very end.</p>
{fig('before', 'The grid just before the switch fires', 'Half a second before the switch. The pink shapes are the Magikoopas casting; the black bob-ombs are parked in the grid, each inside a dotted outline.')}
<p>The switch fires a fraction of a second after landing 160. The blocks turn solid, the bob-ombs go off, and the Magikoopas that were standing on them drop off the screen.</p>
{fig('after', 'The counter reads 15/15', 'A second and a half later. The counter at the top left reads 15/15. One of the sixteen is still alive somewhere, which is fine: the goal asks for fifteen.')}

<h2>Finishing</h2>
<p>Now hold UP. Mario takes the door above the note block, even in mid-bounce, and comes out in front of the castle. Three 1-Up mushrooms walk over to him; they are real and harmless.</p>
{fig('goal', 'The goal screen', 'The goal screen. The pole is to the left of the castle, so you reach it from behind.')}
<p>Walk left. Mario stops against the block at the foot of the pole, so jump there to grab it. The clock showed 130 when the switch fired and 120 on the pole, so there is no hurry.</p>
{fig('pole', 'Mario on the goal pole', 'On the pole, about ten seconds after the switch.')}

<h2 id="checked">What was and was not checked</h2>
<table class="check">
<tr><th>The sequence clears the course</th><td><span class="y">Yes, in the real game code.</span> It was run in a recompiled build of the game, version 3.0.3, on a Mac. The counter read 15/15, Mario took the door and the pole, and the course-clear sequence played.</td></tr>
<tr><th>Only DOWN was used in the lock</th><td><span class="y">Yes.</span> The script pressed nothing but DOWN from the last pipe until the switch. All {n_up} normal bounces used up a random number at the expected moment and none of the {n_dn} ducks did.</td></tr>
<tr><th>The route to the lock is real</th><td><span class="y">Yes.</span> No memory edits: both pipes, the hidden blocks, the lift and the door are played by the script.</td></tr>
<tr><th>The prediction matched</th><td><span class="y">Yes.</span> A small model of the lock predicted all 8,273 random numbers the lock used and named the fifteen Magikoopas that would die. The game agreed on every one.</td></tr>
<tr><th>A person has played it</th><td><span class="n">Not yet.</span> The script held DOWN for a full second around each ducked landing, which a person can do, but nobody has.</td></tr>
<tr><th>It works on a Switch</th><td><span class="n">Not checked.</span> The run used the course as the game's title-screen course, which has the same clear condition and clock. If a console differed in when Mario arrives or in the one-second rhythm, the sequence would fail.</td></tr>
<tr><th>There is a margin</th><td><span class="n">No.</span> Exactly fifteen die. Four of them are caught at the edge of a bob-omb's reach rather than standing right on it. The game killed all four, but there is no spare.</td></tr>
</table>

<h2>Why a password could be found at all</h2>
<p>The video's argument goes like this: fifteen Magikoopas have to land on particular cells out of a couple of hundred, so the chance for a random password is about one in 2<sup>72</sup>, and no computer can try that many. The arithmetic is fine. What it leaves out is that nobody has to guess.</p>
<p>The game's random numbers are not random to someone who can read the game. They are one fixed list, the same every time, and the lock reads from it in order. A normal bounce just throws one number away. So the only thing a password changes is which Magikoopa gets which number. Each Magikoopa also keeps a counter that decides which columns it can teleport to, and a rhythm that decides when. Those change slowly, so over the two and a half minutes they can be steered: get all sixteen onto the right count, arriving at the right moment, at a stretch of the list where the right numbers come up.</p>
<p>Steering gets you close, not home. From there it is a search. A graphics card went through about ten hours of candidate passwords and found roughly a hundred that kill fourteen before it found one that kills fifteen. That ratio was measured separately and comes out near one in seventy, so the search ran about as long as it should have.</p>
<p>The first password it produced was wrong, and usefully so. The model said fifteen; the game said fourteen. One Magikoopa had started to vanish on the exact frame the switch fired, and the game does not count that as standing there. The rule was corrected and the second password is the one on this page.</p>

<h2>What I learned</h2>
<ul>
<li><strong>Counting outcomes is not the same as measuring difficulty.</strong> A lock is as strong as the cheapest way to open it, and the cheapest way is rarely to try every key.</li>
<li><strong>A fixed random sequence is a secret only until someone reads the program.</strong> After that it is a table.</li>
<li><strong>Slow state is a handle.</strong> Anything in a chaotic system that changes slowly can be pushed where you want it over many steps, even when single steps look unpredictable.</li>
<li><strong>The real system gets the last word.</strong> The model was right about thousands of random numbers and wrong about one frame, and only running the game showed it.</li>
<li><strong>Say what was not tested.</strong> "It clears on a computer, by script" is a smaller claim than "it works", and it is the true one.</li>
</ul>

<footer>Written 12 November 2026. The sequence was found and checked on the course as downloaded that week; if the course is re-uploaded with any change, it will not carry over. Page design: Hallmark, arcade (ember/grille), with system fonts so the file needs no network.</footer>
</main></body></html>'''
open(OUT, 'w').write(html)
print(len(html) // 1024, 'KB;', len(runs), 'runs; longest hold', longest_dn, 'longest rest', longest_up)
