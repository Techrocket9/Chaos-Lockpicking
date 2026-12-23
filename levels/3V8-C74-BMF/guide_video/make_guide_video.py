#!/usr/bin/env python3
"""make_guide_video.py: the captioned guide video of the 23c0120065 clear of 3V8-C74-BMF.

    python3 -I levels/3V8-C74-BMF/guide_video/make_guide_video.py <raw.mp4> <out.mp4>

<raw.mp4> is recomp/record_run.sh's recording (PRE=1.0, so the first player update is at 1.0 s) of
extracted/levels/3V8-C74-BMF/simwork/win/win_23c0120065.pad: make_pad.build([4, 6, 9, 10, 21],
[5, 15, 16, 17, 18, 22], pipe_b=4940, pipe_c=5560, end=5800) followed by ending.pad's goal room from 5,560 on.

The video starts with a still of the course start under a title card (INTRO seconds of silence), then the recording
in real time with captions, a diagram of the two block rows, and the pad's input. Caption times come from the pad's
positions through PAUSES: the pad is clocked on player updates, which stop for part of each pipe trip, and the three
pauses were read off the 2026-12-20 recording (blackdetect, and frames at the first spring hit, the flip and the
24/24: the flip shows at 84.25 s, the 24/24 at 96.0 s). Another recording of the same pad has the same pauses; a
different pad needs them measured again.

Writes the overlay PNGs (card.swift, compiled once) and ffmpeg's lists to <out's folder>/guide_work/, and encodes
with hevc_videotoolbox.
"""
import shutil, hashlib, json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
FFMPEG, FFPROBE = (shutil.which(x) or f'/opt/homebrew/bin/{x}' for x in ('ffmpeg', 'ffprobe'))
PAD = 'extracted/levels/3V8-C74-BMF/simwork/win/win_23c0120065.pad'
INTRO = 7.0                       # seconds of title card before the recording
STILL_AT = 1.45                   # the recording's frame used under the title card
# (pad position from which, seconds the pad clock has lost by then): the start pipe, the green pipe's trip, the blue pipe
PAUSES = [(0, 0.0), (172, 1.08), (4985, 3.12), (5600, 4.20)]
SPRINGS = [1, 3, 6, 7, 18]            # upper row, block numbers from the left (tiles 4, 6, 9, 10, 21)
PSWITCHES = [2, 12, 13, 14, 15, 19]   # lower row (tiles 5, 15, 16, 17, 18, 22)


def T(p):
    """Output-video time of pad position p."""
    off = [o for q, o in PAUSES if p >= q][-1]
    return INTRO + 1.0 + p / 60 + off


def pad_runs(path):
    """[(first position, end position, frozenset of buttons)] of the pad file."""
    out, u = [], 0
    for line in open(path):
        n, *b = line.split()
        b = frozenset(x for x in b if x != '-')
        if out and out[-1][2] == b: out[-1] = (out[-1][0], u + int(n), b)
        else: out.append((u, u + int(n), b))
        u += int(n)
    return out


def main():
    raw, out = sys.argv[1], sys.argv[2]
    work = os.path.join(os.path.dirname(os.path.abspath(out)), 'guide_work')
    os.makedirs(work, exist_ok=True)
    card = os.path.join(work, 'card')
    if not os.path.exists(card) or os.path.getmtime(card) < os.path.getmtime(f'{HERE}/card.swift'):
        subprocess.run(['swiftc', '-O', f'{HERE}/card.swift', '-o', card], check=True)
        for f in os.listdir(work):                 # pictures drawn by an older card are stale
            if f.startswith('ov_'): os.remove(os.path.join(work, f))
    dur = float(subprocess.run([FFPROBE, '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', raw],
                               capture_output=True, text=True, check=True).stdout)
    END = INTRO + dur

    els = []                       # (t0, t1, slot, element); one element per slot at a time
    def box(t0, t1, lines, slot='cap', x=900, y=128, align='center', width=None):
        e = {'x': x, 'y': y, 'align': align, 'lines': lines}
        if width: e['width'] = width
        els.append((t0, t1, slot, ('box', e)))
    def panel(t0, t1, title, note, upper_done, lower_done, active, bottom=1068):
        rows = [{'label': 'Upper row: springs', 'sub': '1st corridor, walking right', 'chosen': SPRINGS,
                 'done': upper_done, 'active': active in ('upper', 'both')},
                {'label': 'Lower row: P-switches', 'sub': '2nd corridor, walking left', 'chosen': PSWITCHES,
                 'done': lower_done, 'active': active in ('lower', 'both')}]
        els.append((t0, t1, 'panel', ('panel', {'bottom': bottom, 'title': title, 'note': note, 'rows': rows})))

    # --- the title card over the still
    box(0, INTRO, ['#ForeverUncleared2 (3V8-C74-BMF): a clear',
                   'Hit these 11 ?-blocks on the way in, then follow the route.',
                   'Nothing in this run is random: the order of the hits and your pace do not matter.',
                   '-Game footage: smm2recomp (Super Mario Maker 2 3.0.3), playing the guide\'s inputs in real time.'],
        slot='title', x=960, y=300)
    panel(0, INTRO, 'The 11 blocks (yellow), counted 1 to 19 from the left end of each row', None, [], [], 'both')

    # --- the input display
    for a, b, btn in pad_runs(PAD):
        if a >= 6310: break
        t0, t1 = T(a), T(b)
        if 'A' in btn: t1 = max(t1, t0 + 0.3)
        words = [w for w in ('LEFT', 'RIGHT', 'DOWN') if w in btn] + (['A'] if 'A' in btn else [])
        box(t0, t1, ['-Input', '#' + ' + '.join(words) if words else '~(nothing)'], slot='input', x=1900, y=128,
            align='right', width=300)
    # A presses are short: a later run's start must not cut the A short, so the next run starts after it
    inp = sorted([e for e in els if e[2] == 'input'], key=lambda e: e[0])
    els[:] = [e for e in els if e[2] != 'input']
    for i, e in enumerate(inp):
        t0 = max(e[0], inp[i - 1][1]) if i else e[0]
        if t0 < e[1]: els.append((t0, e[1], 'input', e[3]))

    # --- the start
    box(T(0), T(172), ['#Walk right onto the blue pipe and press DOWN'])

    # --- the corridors: the diagram, with each block turning green as it is hit
    hits_s = [323, 344, 376, 387, 504]          # pad positions of the jumps (make_pad.build's plain route)
    hits_p = [598, 640, 651, 662, 672, 779]
    note = 'Stand under the middle of a block to jump: near the line between two blocks, one jump hits both.'
    marks = [(T(p) + 0.15, 'S', n) for p, n in zip(hits_s, SPRINGS)] + \
            [(T(p) + 0.15, 'P', n) for p, n in zip(sorted(hits_p), sorted(PSWITCHES, reverse=True))]
    cuts = [T(180) + 0.3] + [m[0] for m in marks] + [T(883) + 2.5]
    drop = T(535)                                # Mario drops into the 2nd corridor at the right end
    for i in range(len(cuts) - 1):
        a, b = cuts[i], cuts[i + 1]
        done_s = [n for t, w, n in marks if w == 'S' and t <= a]
        done_p = [n for t, w, n in marks if w == 'P' and t <= a]
        segs = [(a, min(b, drop)), (max(a, drop), b)] if a < drop < b else [(a, b)]
        for s0, s1 in segs:
            if s1 <= s0: continue
            if len(done_s) + len(done_p) == 11:
                title, act = 'All 11 blocks hit', 'both'
            elif s0 < drop:
                title, act = '1st corridor: walk RIGHT and jump under each yellow block of the row above you', 'upper'
            else:
                title, act = '2nd corridor: walk LEFT and jump under each yellow block of the row above you', 'lower'
            panel(s0, s1, title, note, done_s, done_p, act)

    # --- to the coin, the fall, the wait
    fall, flip = T(2197), T(4930)
    coin = T(883)
    box(T(780) + 0.5, coin, ['#Keep walking left to the wall and stand in the coin',
                             'You have until the timer reads about 466: plenty of time.'])
    t = coin
    while t < fall - 0.2:
        n = int(fall - t + 0.999)
        box(t, min(t + 1.0, fall - 0.2), ['#Stand in the coin, touch nothing', f'The floor goes in {n} s (timer about 465)'])
        t += 1.0
    box(fall - 0.2, fall + 3.0, ['#The fall', 'Mario drops into a cell beside the chamber. Counter: 5/24.'])
    t = fall + 3.0
    while t < flip - 1.5:
        n = int(flip - t + 0.999)
        box(t, min(t + 1.0, flip - 1.5), ['#Wait, touch nothing', f'The P-switch starts in {n} s (timer about 420)'])
        t += 1.0
    box(flip - 1.5, flip, ['#Get ready to hold RIGHT', 'The floor under Mario drops when the P-switch music starts'])
    box(flip, flip + 1.0, ['#Hold RIGHT now: into the green pipe', 'Counter: 10/24'])
    box(flip + 1.0, INTRO + 91.6, ['#Mario rides out and back on his own', 'No input needed while he is away.'])
    boom = INTRO + 95.9
    box(INTRO + 91.6, boom, ['#Back out: 12/24', 'The lit Bob-ombs blow about 4 s later. The counter must reach 24.'])
    box(boom, INTRO + 98.0, ['#24/24: hold RIGHT into the blue pipe',
                             'Do it at once: the floor goes when the P-switch music ends.'])

    # --- the goal room
    box(INTRO + 99.3, T(5800), ['#Goal room: let go of the stick',
                                'Mario is thrown left and slides to the wall. Holding RIGHT drops him in the pit.'])
    box(T(5800), T(5930), ['#Walk right to the pit and jump under the 3 hidden blocks',
                           'They hang one tile above Mario over the last 3 tiles of floor. Go slowly near the edge.'])
    box(T(5930), T(6050), ['#Walk back left, clear of the blocks'])
    box(T(6050), T(6180), ['#Jump up onto the blocks'])
    box(T(6180), T(6215), ['#From their right end, jump to the gate\'s ground',
                           'Not too far: a spike trap hangs on the gate\'s far post.'])
    gate = INTRO + 109.3
    box(T(6215), gate, ['#Walk right through the gate'])
    box(gate, gate + 2.5, ['#Course clear!'])
    box(gate + 2.5, END, ['#Course clear: 24/24',
                          'Upper row (springs), 1st corridor walking right: blocks 1, 3, 6, 7, 18',
                          'Lower row (P-switches), 2nd corridor walking left: blocks 19, 15, 14, 13, 12, 2',
                          '-Blocks counted from the left end of each row. Any order, any pace: nothing here is random.'], slot='title', x=960,
        y=260)
    panel(gate + 2.5, END, 'The 11 blocks', None, SPRINGS, PSWITCHES, 'both')

    # --- one overlay picture per stretch between changes
    times = sorted({0.0, END} | {min(max(e[0], 0), END) for e in els} | {min(max(e[1], 0), END) for e in els})
    seq = []
    for a, b in zip(times, times[1:]):
        if b - a < 1e-6: continue
        mid = (a + b) / 2
        act = {}
        for e in els:
            if e[0] <= mid < e[1]:
                act[e[2]] = e[3]               # later elements win a slot
        spec = {'boxes': [v[1] for k, v in sorted(act.items()) if v[0] == 'box'],
                'panel': next((v[1] for v in act.values() if v[0] == 'panel'), None)}
        if spec['panel'] is None: del spec['panel']
        key = hashlib.sha1(json.dumps(spec, sort_keys=True).encode()).hexdigest()[:16]
        png = os.path.join(work, f'ov_{key}.png')
        if not os.path.exists(png):
            js = os.path.join(work, f'ov_{key}.json')
            json.dump(spec, open(js, 'w'), ensure_ascii=False)
            subprocess.run([card, js, png], check=True)
        if seq and seq[-1][0] == png: seq[-1][2] = b
        else: seq.append([png, a, b])
    lst = os.path.join(work, 'overlay.txt')
    with open(lst, 'w') as f:
        f.write('ffconcat version 1.0\n')
        for png, a, b in seq: f.write(f"file '{png}'\nduration {b - a:.6f}\n")
        f.write(f"file '{seq[-1][0]}'\n")
    print(f'{len(seq)} overlay stretches, {len({s[0] for s in seq})} pictures; video {END:.2f} s')

    still = os.path.join(work, 'still.png')
    subprocess.run([FFMPEG, '-v', 'error', '-y', '-ss', str(STILL_AT), '-i', raw, '-frames:v', '1', still], check=True)
    fc = (f'[0:v]format=yuv420p,setsar=1,fps=60[s];[2:v]setsar=1[r];[s][1:a][r][2:a]concat=n=2:v=1:a=1[v][a];'
          f'[3:v]format=rgba[o];[v][o]overlay=0:0:eof_action=pass:repeatlast=1,format=yuv420p[out]')
    subprocess.run([FFMPEG, '-v', 'error', '-stats', '-y',
                    '-loop', '1', '-framerate', '60', '-t', str(INTRO), '-i', still,
                    '-f', 'lavfi', '-t', str(INTRO), '-i', 'anullsrc=r=48000:cl=stereo',
                    '-i', raw,
                    '-f', 'concat', '-safe', '0', '-i', lst,
                    '-filter_complex', fc, '-map', '[out]', '-map', '[a]',
                    '-c:v', 'hevc_videotoolbox', '-q:v', '70', '-tag:v', 'hvc1', '-r', '60',
                    '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', out], check=True)


if __name__ == '__main__':
    main()
