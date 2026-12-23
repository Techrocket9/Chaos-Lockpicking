#!/usr/bin/env python3
"""montage.py: a montage of every distinct 23/24 input, the chamber part only, each clip watermarked with its input
(2026-12-09): from the moment the code is entered and Mario is in the chamber, without the setup or the aftermath.

    python3 -I levels/3V8-C74-BMF/montage/montage.py list            the inputs, and the ones left out and why
    python3 -I levels/3V8-C74-BMF/montage/montage.py record          record every input not yet recorded (restartable)
    python3 -I levels/3V8-C74-BMF/montage/montage.py build [out.mp4] cut, watermark and join the recordings

Which inputs: every input whose game check (simwork/coord/candidates_log.txt) ended at 23/24, by its latest check at
the plain route's start state (k = 152 - 4n; a few were checked at a wrong state before 2026-11-23 and are left out
unless a check at the right one also gave 23). Two inputs that differ by one block swapped for another and end with
the same deaths and knock-outs are one clear (the runs merge; mostly spring x 9 <-> x 15, README "the duplicate
near-misses looked at again"): the first found is kept. Clips are in the order found.

Each take: make_pad.py's plain route with the input's hits, no pipe (Mario stays in his cell), the pad ending at
END = 5,030 (100 updates after the flip on 4,930), recorded by recomp/record_run.sh (visible window, normal speed,
audio). Before each take it waits until no game instance runs (the watcher's checks), and a take with more than
LATE_MAX late frames is recorded again (up to three times). From update 883 to the end Mario stands still and no
area change happens, so the take's last frame is update END and each frame before it one update earlier: the clip
is the last (END - START) / 60 seconds (47.7 s). Checked on the test take of 0086090588: the blast on 2,197 is at
85.767 - 2,833 / 60 = 38.55 s of it, the camera is down in the chamber a second and a half later, and the flip shows
1.6 s before the end. A take is kept when the game presented its frames in at most MISSED_MAX more slots than frames
and the recorder lost no picture (frames 24 ms after the one before, the recorder's "late" count, are harmless).
"""
import shutil, collections, json, os, re, subprocess, sys, time

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
LV = os.path.join(P, 'levels/3V8-C74-BMF')
sys.path.insert(0, LV)
os.chdir(P)                     # (dup_report.LOG is relative to the repo root)
import dup_report, make_pad

W = os.path.join(P, 'extracted/levels/3V8-C74-BMF/montage')     # takes/<mask>.mp4, work/<mask>/, clips/, wm/
TITLE_MOD = os.path.join(P, 'extracted/levels/3V8-C74-BMF/title_mod')
FFMPEG = shutil.which('ffmpeg') or '/opt/homebrew/bin/ffmpeg'
END = 5030
START = int(os.environ.get('START', '2170'))   # half a second before the blast on 2,197 that drops the items
MISSED_MAX = 3                                 # game frames a take may have missed (presented in fewer slots)


def pop(m): return bin(m).count('1')
def items(m): return [4 + i for i in range(19) if m >> i & 1], [4 + i for i in range(19) if m >> (19 + i) & 1]


def inputs(verbose=False):
    R = dup_report.parse_log(dup_report.LOG)
    by = collections.OrderedDict()
    for r in R: by.setdefault(r['mask'], []).append(r)
    keep, out = [], []
    for m, v in by.items():
        n = pop(int(m, 16))
        right = [r for r in v if r['k'] in (None, 152 - 4 * n)]
        if not any(r['end'] == 23 for r in v): continue
        if not right: out.append((m, 'checked only at a wrong start state (k %s, not %d)' % (v[-1]['k'], 152 - 4 * n))); continue
        if right[-1]['end'] != 23: out.append((m, 'latest check at the right start state ended at %s/24' % right[-1]['end'])); continue
        keep.append((m, right[-1]))
    def exact(r): return (tuple(sorted((d[0], d[1], tuple(d[2])) for d in r['deaths'])), tuple(sorted(tuple(x) for x in r['knocked'])))
    # every Bob-omb dies on the flip (4,930) with the same serials, so equal deaths alone mean only equal tiles; two
    # inputs are one clear when their deaths agree and their masks differ by one block swapped for another (a spring
    # dropped at x 9 lands where the x 15 one has got to and the runs are bit-identical from update 2,434 on)
    keep.sort(key=lambda t: t[1]['time'])
    seen, uniq = collections.defaultdict(list), []
    for m, r in keep:
        e, mi = exact(r), int(m, 16)
        twin = next((o for o in seen[e] if pop(mi ^ int(o, 16)) == 2 and pop(mi & ~int(o, 16)) == 1), None)
        if twin: out.append((m, 'the same run as %s from the merge on (one block swapped, the same deaths)' % twin)); continue
        seen[e].append(m); uniq.append((m, r))
    if verbose:
        print(f'{len(uniq)} clears to record ({len(by)} inputs in the log, {sum(1 for v in by.values() if any(r["end"] == 23 for r in v))} ever at 23/24)')
        for m, r in uniq:
            s, p = items(int(m, 16)); print(f'  {m}  {r["time"]}  springs {s}  P-switches {p}')
        print(f'left out: {len(out)}')
        for m, why in out: print(f'  {m}  {why}')
    return [m for m, _ in uniq]


def missed(work):
    """slots the game's presented frames missed, plus the pictures the recorder lost or left out"""
    t = open(os.path.join(work, 'report.txt')).read()
    m = re.search(r'the game presented (\d+) frames in (\d+) slots', t)
    lost = sum(int(x) for x in re.findall(r'(?:pictures lost in the recorder|pictures left out): (\d+)', t))
    return (int(m[2]) - int(m[1]) if m else 999) + lost


def record():
    ms = inputs()
    os.makedirs(os.path.join(W, 'takes'), exist_ok=True)
    for i, m in enumerate(ms):
        out = os.path.join(W, 'takes', m + '.mp4')
        if os.path.exists(out): continue
        mk = int(m, 16); s, p = items(mk)
        pad = os.path.join(W, 'takes', m + '.pad')
        open(pad, 'w').write(make_pad.build(springs=s, pswitches=p, pipe_b=None, pipe_c=None, end=END))
        best = None  # (missed, path) of the cleanest failed take, kept if no take passes
        for attempt in range(3):
            # a visible window needs a display: with the lid closed (or no screen) the helper lists none and the
            # recorder stops at once, so wait for one, and for the watcher's game checks to end
            while not json.loads(subprocess.run([os.path.join(P, 'extracted/record/winrect')], capture_output=True, text=True).stdout or '{}').get('displays'):
                time.sleep(30)
            # the watcher checks candidates nearly back to back (2026-12-09: one every 3 to 5 minutes), so waiting for
            # none left the recorder idle most of the time; record beside one check (the missed-frame test still
            # guards each take)
            while len(subprocess.run(['pgrep', '-x', 'smm2recomp'], capture_output=True, text=True).stdout.split()) >= 2:
                time.sleep(5)
            work = os.path.join(W, 'work', m)
            tmp = os.path.join(W, 'takes', m + '.tmp.mp4')
            env = dict(os.environ, TITLE_MOD=TITLE_MOD, WORK=work, OTHERS="1")
            r = subprocess.run(['sh', os.path.join(P, 'recomp/record_run.sh'), pad, tmp], cwd=P, env=env,
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            miss = missed(work) if r.returncode == 0 else None
            print(time.strftime('%H:%M:%S'), f'{i + 1}/{len(ms)} {m} attempt {attempt + 1}: exit {r.returncode}, missed {miss}', flush=True)
            if r.returncode == 0 and miss is not None and miss <= MISSED_MAX:
                os.replace(tmp, out); break
            if r.returncode != 0: print(r.stdout[-1500:], flush=True)
            elif miss is not None and (best is None or miss < best[0]):
                best = (miss, os.path.join(W, 'takes', m + '.best.mp4')); os.replace(tmp, best[1])
            time.sleep(20)
        else:
            # no take passed: keep the cleanest one (2026-12-10)
            if best is not None:
                os.replace(best[1], out)
                print(time.strftime('%H:%M:%S'), f'{i + 1}/{len(ms)} {m}: no clean take, kept the best (missed {best[0]})', flush=True)


def build(final):
    ms = [m for m in inputs() if os.path.exists(os.path.join(W, 'takes', m + '.mp4'))]
    os.makedirs(os.path.join(W, 'clips'), exist_ok=True); os.makedirs(os.path.join(W, 'wm'), exist_ok=True)
    wmexe = os.path.join(W, 'watermark')
    if not os.path.exists(wmexe):
        subprocess.run(['swiftc', '-O', '-o', wmexe, os.path.join(LV, 'montage/watermark.swift')], check=True)
    dur = (END - START) / 60
    lst = []
    for i, m in enumerate(ms):
        take = os.path.join(W, 'takes', m + '.mp4'); clip = os.path.join(W, 'clips', m + '.mp4')
        lst.append(clip)
        if os.path.exists(clip) and os.path.getmtime(clip) > os.path.getmtime(take): continue
        s, p = items(int(m, 16))
        wm = os.path.join(W, 'wm', m + '.png')
        subprocess.run([wmexe, wm, '560', '6', f'{m}   ({i + 1} of {len(ms)})',   # between the game's counter and score
                        f'springs     {" ".join(map(str, s)) or "none"}', f'P-switches  {" ".join(map(str, p)) or "none"}'], check=True)
        total = float(subprocess.run([FFMPEG.replace('ffmpeg', 'ffprobe'), '-v', 'error', '-show_entries', 'format=duration', '-of',
                                      'csv=p=0', take], capture_output=True, text=True).stdout)
        ss = max(0.0, total - dur)
        # intermediate: H.264 at high quality, so the join is a plain stream copy and only the final encode is H.265
        subprocess.run([FFMPEG, '-v', 'error', '-y', '-ss', f'{ss:.4f}', '-i', take, '-i', wm, '-filter_complex',
                        '[0:v][1:v]overlay=0:0:format=auto,format=yuv420p[v]', '-map', '[v]', '-map', '0:a',
                        '-c:v', 'libx264', '-preset', 'fast', '-crf', '14', '-r', '60', '-c:a', 'aac', '-b:a', '192k',
                        '-ar', '48000', '-ac', '2', clip], check=True)
        print(f'{i + 1}/{len(ms)} {m}: clip from {ss:.2f} s of {total:.2f} s', flush=True)
    cat = os.path.join(W, 'clips.txt')
    open(cat, 'w').write(''.join(f"file '{c}'\n" for c in lst))
    subprocess.run([FFMPEG, '-v', 'error', '-y', '-f', 'concat', '-safe', '0', '-i', cat, '-c:v', 'hevc_videotoolbox', '-q:v', '70',
                    '-tag:v', 'hvc1', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', final], check=True)
    print('wrote', final, f'({len(lst)} clips, {len(lst) * dur / 60:.1f} min)')


if __name__ == '__main__':
    c = sys.argv[1] if len(sys.argv) > 1 else ''
    if c == 'list': inputs(verbose=True)
    elif c == 'record': record()
    elif c == 'build': build(sys.argv[2] if len(sys.argv) > 2 else os.path.join(P, 'extracted/levels/3V8-C74-BMF/video/montage_23of24.mp4'))
    else: print(__doc__); sys.exit(2)
