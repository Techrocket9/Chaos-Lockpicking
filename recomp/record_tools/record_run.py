#!/usr/bin/env python3
"""Run the lock course visibly at normal speed with a pad script and record the game window to a 1080p60 H.264 .mp4.

Usage (through record_run.sh): record_run.sh <pad file> <out.mp4>

What it does:
  1. starts one visible game instance (no RECOMP_NO_DISPLAY_PACE, no LARECOMP_HIDDEN, normal priority) with the pad
     script, the title layout hidden (LOCK_HIDE_TITLE=1), the recomp's update notice off, its own settings file, and
     the game's mixed audio written to a WAV (LARECOMP_AUDIO_WAV). The window's drawable is 1920 pixels wide and a
     little taller than 1080: the game draws its 1920 x 1080 picture in the middle, so the window's rounded corners
     fall in the black bars above and below it;
  2. records that window, and nothing else, with ScreenCaptureKit's single-window filter (recomp/record_tools/wincap.swift):
     the window's own content is captured even while other windows cover it, and no other part of the desktop can end
     up in the file (a capture of a screen region would record whatever is in front). The window is looked at at the
     display's refresh rate and every picture it shows is stored once, with the time it appeared;
  3. stops when the game exits (the pad script ran out) or when player updates have stopped for STALL seconds (the
     course-clear sequence takes the player away, and the script's clock with him);
  4. cuts the capture to the run (from PRE seconds before the first player update to the last one), gives every
     picture its own 1/60 s frame, in order (a picture is shown again only where the game's picture really stood
     still for a frame or more), crops to the game's 1920 x 1080 picture, adds the audio, and prints what it measured.

Why step 4 is not a plain resample: on a 120 Hz display the game's 60 frames a second do not land on every other
refresh (pairs 8 ms apart, then 25 ms, are common), so sampling the screen every 1/60 s repeats some game frames and
loses others. Looking 120 times a second catches each one; the output then holds each exactly once.

Environment (all optional):
  OTHERS=1         record although another game instance is running (a hidden trial server at background priority,
                   say); by default the recorder refuses, so that nothing competes for the 60 frames a second
  HIDE_TITLE=0     leave the title logo / "Press L + R" / copyright / version on screen (default 1: hidden)
  PRE=1.0          seconds kept before the first player update; PRE=all keeps the capture from its first frame
  STALL=6          seconds without a player update before the run is taken to be over; the recording keeps them, so
                   after a cleared course it shows that much of the course-clear sequence (raise it to see more)
  SOUND=1          also play the game's sound through the speakers while recording (default: silent; the audio goes
                   into the recording either way). Not tested: with a sound device the game paces its audio by the
                   device instead of the clock, which should not change the result
  AUDIO=0          no audio track
  CRF=18           x264 quality of the final file
  KEEP_RAW=1       keep the raw capture (cap.mov, and cap.mov.looks.txt: every look and whether it was a new picture)
  WORK=<dir>       work folder (default extracted/record/<out name>): logs, trace, audio.wav, report.txt
  SMM2_SEED, TITLE_MOD (required), LOCK_*   as for recomp/run_course.sh

Screen recording needs the "Screen & System Audio Recording" permission for the app this is started from (Terminal,
iTerm, Claude ...). The script only reads that setting; if it is off it says so and stops.
Exit status: 0 done, 2 usage / environment, 3 no screen-recording permission, 4 the capture or the encode failed.
"""
import json, math, os, re, shutil, signal, statistics, struct, subprocess, sys, threading, time

P = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))   # the repo root
R = os.path.join(P, 'reference/smm2recomp/recomp')
FFMPEG = os.environ.get('FFMPEG', '/opt/homebrew/bin/ffmpeg')
FFPROBE = os.environ.get('FFPROBE', os.path.join(os.path.dirname(FFMPEG), 'ffprobe'))
OUT_W, OUT_H, FPS = 1920, 1080, 60
BAR = 24  # points of black above and below the picture (the window's corner radius is smaller)
LATE_MS = 24  # the game logs each frame it presents this long after the one before (a 60 Hz slot is 16.7 ms)
SETTINGS = ('aspect = original\nfullscreen = 0\nvolume = 1.00\nskip_intro = 0\nshow_fps = 0\nshow_memory = 0\n'
            'frame_gen = off\nantialias = off\nresolution = 1x\naspect_asked = 1\nmenu_tip_seen = 1\n')


def die(code, msg):
    print('record_run: ' + msg, file=sys.stderr)
    sys.exit(code)


def run(cmd, **kw):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, **kw)


def epoch_minus_uptime():  # capture timestamps are host uptime (mach absolute time: does not count sleep)
    return statistics.median(time.time() - time.clock_gettime(time.CLOCK_UPTIME_RAW) for _ in range(9))


def probe(path, entries, stream=None):
    cmd = [FFPROBE, '-v', 'error'] + (['-select_streams', stream] if stream else []) + ['-show_entries', entries, '-of', 'json', path]
    return json.loads(run(cmd).stdout or '{}')


def trace_updates(path):
    """number of records in a RECOMP_TRACE_OUT file"""
    with open(path, 'rb') as f: d = f.read()
    n = o = 0
    while o + 24 <= len(d):
        magic, idx, addr, btn, ln = struct.unpack_from('<IiQIi', d, o)
        if magic != 0x31435254: break
        o += 24 + ln
        if o + 4 > len(d): break
        k, = struct.unpack_from('<i', d, o); o += 4
        for _ in range(k):
            if o + 12 > len(d): return n
            p, l = struct.unpack_from('<Qi', d, o); o += 12 + l
        if o > len(d): break
        n += 1
    return n


def slots(times, n_out, phase=0.25):
    """times: when each stored picture appeared, in 1/60 s from the start of the cut (ascending; may start below 0
    and run past n_out). Returns each picture's slot and how many output frames it gets. A picture takes the slot
    floor(time + phase), or the next free one when pictures come closer together than 1/60 s; it stays until the
    next picture's slot. So no picture inside the cut is left out, and one is repeated only when the next came more
    than a slot later."""
    s, prev = [], None
    for x in times:
        v = math.floor(x + phase)
        if prev is not None and v <= prev: v = prev + 1
        s.append(v); prev = v
    counts = []
    for i, v in enumerate(s):
        nxt = s[i + 1] if i + 1 < len(s) else n_out
        counts.append(max(0, min(nxt, n_out) - max(v, 0)))
    return s, counts


def best_slots(times, n_out):
    """The game's frames do not arrive on the output's 60 Hz grid: each lands on a display refresh (120 Hz here), a
    little early or late, and after every loading pause the game's rhythm starts at a new phase. Where the grid's
    lines fall between the frames is free, and a bad choice turns one slightly late frame into a repeated frame with
    every later one shown a slot late. So, for each stretch of motion (pictures less than 3 slots apart), take the
    phase that needs the fewest repeated frames inside it; the stills between stretches take up the difference. A
    frame still repeated inside a stretch is one the picture really stayed on screen for (the game missed a frame or
    drew the same picture twice)."""
    starts = [0] + [i for i in range(1, len(times)) if times[i] - times[i - 1] >= 3.0]
    s = []
    for a, b in zip(starts, starts[1:] + [len(times)]):
        seg, base, best = times[a:b], (s[-1] + 1 if s else None), None
        for phase in [i / 20 for i in range(20)]:
            ss, prev = [], None
            for x in seg:
                v = math.floor(x + phase)
                if prev is not None and v <= prev: v = prev + 1
                elif prev is None and base is not None and v < base: v = base
                ss.append(v); prev = v
            cost = ((ss[-1] - ss[0] + 1) - len(ss), max(v - x for v, x in zip(ss, seg)) > 1.0, abs(phase - 0.5))
            if best is None or cost < best[0]: best = (cost, ss)
        s += best[1]
    counts = []
    for i, v in enumerate(s):
        nxt = s[i + 1] if i + 1 < len(s) else n_out
        counts.append(max(0, min(nxt, n_out) - max(v, 0)))
    return s, counts


def ranges(idx):
    out = []
    for i in idx:
        if out and i == out[-1][1] + 1: out[-1][1] = i
        else: out.append([i, i])
    return out


def main():
    if len(sys.argv) != 3: die(2, 'usage: record_run.sh <pad file> <out.mp4>')
    pad, out = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
    if not os.path.isfile(pad): die(2, f'{pad}: no such pad script')
    if not out.endswith('.mp4'): die(2, 'the output must be an .mp4')
    env_get = os.environ.get
    work = os.path.abspath(env_get('WORK', os.path.join(P, 'extracted/record', os.path.basename(out)[:-4])))
    stall = float(env_get('STALL', '6')); pre = env_get('PRE', '1.0'); crf = env_get('CRF', '18')
    want_audio = env_get('AUDIO', '1') != '0'
    game = os.path.join(R, 'build/smm2/smm2recomp')
    for f in (game, FFMPEG, FFPROBE):
        if not os.path.exists(f): die(2, f'{f} not found')
    if run(['pgrep', '-x', 'smm2recomp']).stdout.strip() and env_get('OTHERS', '0') != '1':
        die(2, 'a game instance (smm2recomp) is already running; one at a time (OTHERS=1 records anyway: the capture '
               'follows this run\'s own window, but a busy machine can cost frames; check the measured figures)')
    os.makedirs(work, exist_ok=True); os.makedirs(os.path.dirname(out), exist_ok=True)
    for f in ('cap.mov', 'audio.wav', 'trace.bin', 'act.bin', 'rng.bin', 'log.txt', 'report.txt'):
        if os.path.exists(os.path.join(work, f)): os.remove(os.path.join(work, f))
    shutil.copyfile(pad, os.path.join(work, 'input.pad'))
    open(os.path.join(work, 'settings.ini'), 'w').write(SETTINGS)
    pad_len = sum(int(l.split()[0]) for l in open(pad).read().split('\n') if l.strip() and not l.startswith('#'))

    # ---- the helpers, the permission, the geometry
    tools = {}
    for name, flags in (('winrect', []), ('wincap', ['-target', os.uname().machine + '-apple-macos14.0'])):
        exe = os.path.join(P, 'extracted/record', name); src = os.path.join(P, 'recomp', 'record_tools', name + '.swift')
        if not os.path.exists(exe) or os.path.getmtime(exe) < os.path.getmtime(src):
            os.makedirs(os.path.dirname(exe), exist_ok=True)
            r = run(['xcrun', 'swiftc', '-O'] + flags + ['-o', exe, src])
            if r.returncode: die(2, f'could not build {name}.swift (Xcode needed):\n' + r.stderr)
        tools[name] = exe
    info = json.loads(run([tools['winrect']]).stdout)
    if not info['access']:
        die(3, 'no screen-recording permission. In System Settings > Privacy & Security > Screen & System Audio '
               'Recording, turn on the app this script was started from (the terminal app, or Claude if Claude ran it), '
               'restart that app, and run this again. Nothing was started.')
    disp = next(d for d in info['displays'] if d['main'])
    scale = disp['pixel_w'] / disp['w']
    win_w, win_h = OUT_W / scale, OUT_H / scale
    if win_w != int(win_w) or win_h != int(win_h) or win_w > disp['w'] or win_h + 2 * BAR > disp['h'] - 60:
        win_w = min(int(disp['w'] * 0.9), int((disp['h'] - 90 - 2 * BAR) * 16 / 9)) // 16 * 16; win_h = win_w * 9 // 16
        print(f'record_run: display {disp["pixel_w"]}x{disp["pixel_h"]} at {scale}x cannot hold a 1920x1080-pixel picture; '
              f'using {int(win_w*scale)}x{int(win_h*scale)} pixels and scaling the result to 1920x1080')
    win_w, win_h = int(win_w), int(win_h)
    cw, ch = round(win_w * scale), round(win_h * scale)

    # ---- the game
    e = dict(os.environ)
    for k in ('RECOMP_NO_DISPLAY_PACE', 'LARECOMP_HIDDEN', 'LARECOMP_NO_AUDIO'): e.pop(k, None)
    e.update(SMM2_SEED=env_get('SMM2_SEED', '4'), SMM2_SEED_ALL='1',
             RECOMP_MOD_DIR=env_get('TITLE_MOD') or die(2, 'set TITLE_MOD to a title-course mod folder (tools/make_title_mod.py)'),
             RECOMP_PAD_SCRIPT=os.path.join(work, 'input.pad'), RECOMP_TRACE_OUT=os.path.join(work, 'trace.bin'),
             RECOMP_TRACE_EXIT='1', RECOMP_TRACE_LEN='0x240', LOCK_ACT_OUT=os.path.join(work, 'act.bin'),
             LOCK_RNG_OUT=os.path.join(work, 'rng.bin'), LARECOMP_WINDOW=f'{win_w}x{win_h + 2 * BAR}',
             LARECOMP_SETTINGS=os.path.join(work, 'settings.ini'), RECOMP_NO_UPDATE_CHECK='1',
             RECOMP_LOG_TIME='1', LARECOMP_LOG_GAPS=str(LATE_MS), LARECOMP_FPS_INTERVAL='1')
    if env_get('HIDE_TITLE', '1') != '0': e['LOCK_HIDE_TITLE'] = '1'
    else: e.pop('LOCK_HIDE_TITLE', None)
    if want_audio: e['LARECOMP_AUDIO_WAV'] = os.path.join(work, 'audio.wav')
    if env_get('SOUND') != '1': e['LARECOMP_NO_AUDIO'] = '1'   # (the WAV is written either way)
    log = open(os.path.join(work, 'log.txt'), 'wb')
    t_launch = time.time()
    gp = subprocess.Popen([game, 'extracted'], cwd=os.path.join(R, 'private/smm2'), env=e, stdout=log, stderr=log)
    awake = subprocess.Popen(['caffeinate', '-d', '-i', '-w', str(gp.pid)])
    cap = None

    def cleanup(*_):
        for p in (cap, gp, awake):
            if p and p.poll() is None: p.kill()
        sys.exit(4)
    signal.signal(signal.SIGINT, cleanup); signal.signal(signal.SIGTERM, cleanup)

    # ---- the capture: the game's window only
    capf = os.path.join(work, 'cap.mov')
    caplog = open(os.path.join(work, 'wincap.log'), 'wb')
    # (the capture's shortest interval between looks is set to half a refresh period: with exactly one period it
    # skips a refresh whenever two fall a little closer together than nominal, and a picture can hide in the gap)
    looks = 2 * max(FPS, round(disp['hz'] or FPS))
    cap = subprocess.Popen([tools['wincap'], str(gp.pid), capf, str(looks), '40', str(win_h + 2 * BAR)],
                           stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=caplog)
    events = {}

    def read_events():
        for line in cap.stdout:
            try:
                caplog.write(line); caplog.flush()
                d = json.loads(line)
            except ValueError: continue
            events[d.get('event', 'error')] = d
    reader = threading.Thread(target=read_events, daemon=True); reader.start()
    t_end = time.time() + 45
    while 'started' not in events and 'error' not in events and cap.poll() is None and gp.poll() is None and time.time() < t_end:
        time.sleep(0.05)
    if 'started' not in events:
        gp.kill(); cap.kill()
        if cap.returncode == 3: die(3, 'no screen-recording permission for the app this was started from (see the top of recomp/record_tools/record_run.py)')
        die(4, f'the capture did not start: {events.get("error", {}).get("error", "no window")} (see {work}/wincap.log and log.txt)')
    st = events['started']
    title_px = st['skip_top']                      # (the window's content is everything below its title bar)
    bar_px = (st['height'] - title_px - ch) // 2   # (the picture is centred in it)
    if abs(st['w'] - win_w) > 0.5 or not 0 <= title_px <= 160 or bar_px < 0 or st['width'] != cw:
        gp.kill(); cap.kill(); die(4, f'unexpected window: {st}')
    crop = f'crop={cw}:{ch}:0:{title_px + bar_px}'
    print(f'record_run: window at ({st["x"]:g}, {st["y"]:g}) points, {st["width"]}x{st["height"]} pixels (title bar {title_px}, bars {bar_px}); '
          f'looking at every refresh of the {disp["hz"]:g} Hz display; the picture is {cw}x{ch}')

    # ---- wait for the end: the game exits when the pad script is done; a stall is the course-clear sequence
    tracef = os.path.join(work, 'trace.bin')
    last_size, last_change, started, how = -1, time.time(), False, 'the pad script ran out (the game exited)'
    hard = time.time() + 60 + pad_len / 60 * 1.5 + 60
    t_kill = None
    while gp.poll() is None:
        time.sleep(0.05)
        if cap.poll() is not None:   # (the window is gone: normally the game exiting, a moment before its process ends)
            try: gp.wait(5); break
            except subprocess.TimeoutExpired: gp.kill(); die(4, f'the capture stopped early (see {work}/wincap.log)')
        sz = os.path.getsize(tracef) if os.path.exists(tracef) else -1
        if sz != last_size: last_size, last_change, started = sz, time.time(), started or sz > 0
        if (started and time.time() - last_change > stall) or time.time() > hard:
            how = f'no player update for {stall:g} s (the course-clear sequence, or a stop)' if time.time() <= hard else 'time limit'
            t_kill = time.time(); gp.terminate()
            try: gp.wait(5)
            except subprocess.TimeoutExpired: gp.kill()
            break
    time.sleep(0.3)
    if cap.poll() is None:                       # (it ends by itself when the window is gone)
        try: cap.stdin.write(b'q'); cap.stdin.flush()
        except OSError: pass
    try: cap.stdin.close()
    except OSError: pass
    try: cap.wait(30)
    except subprocess.TimeoutExpired: cap.kill()
    reader.join(5); log.close(); caplog.close()
    done = events.get('done')
    if not done or not os.path.exists(capf) or os.path.getsize(capf) < 10000:
        die(4, f'no capture was written (see {work}/wincap.log)')
    if not started: die(4, f'the game made no player update (see {work}/log.txt)')

    # ---- clocks: capture timestamps are host uptime; the trace file gives the first and last player update
    off = epoch_minus_uptime()
    pk = run([FFPROBE, '-v', 'error', '-select_streams', 'v:0', '-show_entries', 'packet=pts_time', '-of', 'csv=p=0', capf]).stdout.split()
    pts = sorted(float(v.strip(',')) for v in pk if v.strip(',') not in ('', 'N/A'))
    if len(pts) < 10: die(4, 'the capture holds almost no frames')
    pts = [p - pts[0] for p in pts]            # (the file starts at its first picture)
    t_v0 = events['first_frame']['pts'] + off  # ... which appeared then
    ts = os.stat(tracef)
    t_first, t_last = ts.st_birthtime, ts.st_mtime   # first / last player update (the file is made on the first)
    n_upd = trace_updates(tracef)
    t_cut0 = t_v0 if pre == 'all' else max(t_v0, t_first - float(pre))
    t_cut1 = (t_last if t_kill is None else t_kill) - 0.10   # (stop before the window is gone)
    t_cut1 = min(t_cut1, t_v0 + pts[-1])
    n_out = int((t_cut1 - t_cut0) * FPS)
    if n_out <= 0: die(4, 'nothing to cut: the capture and the run do not overlap')
    dur = n_out / FPS
    s, counts = best_slots([(p - (t_cut0 - t_v0)) * FPS for p in pts], n_out)

    # ---- audio: the WAV is written as it is rendered, so its last byte was written at its mtime
    wav = os.path.join(work, 'audio.wav'); audio_in, audio_note = [], 'none'
    if want_audio and os.path.exists(wav) and os.path.getsize(wav) > 44 + 48000 * 8:
        ws = os.stat(wav); frames = (ws.st_size - 44) // 8
        with open(wav, 'r+b') as f:   # (the header is only brought up to date now and then: set the real length)
            f.seek(4); f.write(struct.pack('<I', 36 + frames * 8)); f.seek(40); f.write(struct.pack('<I', frames * 8))
        os.utime(wav, (ws.st_atime, ws.st_mtime))
        t_a0 = ws.st_mtime - frames / 48000
        a_ss = t_cut0 - t_a0
        audio_in = (['-ss', f'{a_ss:.4f}'] if a_ss >= 0 else ['-itsoffset', f'{-a_ss:.4f}']) + ['-i', wav]
        audio_note = (f'{frames/48000:.2f} s at 48 kHz stereo; its first sample falls {t_a0 - ws.st_birthtime:+.2f} s from when the '
                      f'file was opened; {t_first - t_a0:.2f} s of it precede the first player update')

    # ---- the final file: every stored picture once (as many frames as slots() gave it), 1920x1080, H.264 + AAC
    vf = crop + ('' if (cw, ch) == (OUT_W, OUT_H) else f',scale={OUT_W}:{OUT_H}:flags=lanczos') + ',setpts=N/(25*TB)'
    dec = subprocess.Popen([FFMPEG, '-hide_banner', '-v', 'error', '-i', capf, '-map', '0:v:0', '-vf', vf, '-pix_fmt', 'yuv420p',
                            '-fps_mode', 'passthrough', '-f', 'rawvideo', '-'], stdout=subprocess.PIPE)
    cmd = [FFMPEG, '-hide_banner', '-y', '-f', 'rawvideo', '-pix_fmt', 'yuv420p', '-s', f'{OUT_W}x{OUT_H}', '-r', str(FPS), '-i', '-']
    cmd += audio_in + ['-t', f'{dur:.4f}', '-map', '0:v:0'] + (['-map', '1:a:0'] if audio_in else [])
    cmd += ['-r', str(FPS), '-c:v', 'libx264', '-preset', 'medium', '-crf', crf, '-pix_fmt', 'yuv420p', '-profile:v', 'high',
            '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-movflags', '+faststart']
    cmd += (['-c:a', 'aac', '-b:a', '192k'] if audio_in else []) + [out]
    enclog = open(os.path.join(work, 'ffmpeg_encode.log'), 'w'); enclog.write(' '.join(cmd) + '\n'); enclog.flush()
    enc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=enclog, stderr=enclog)
    size, got, written = OUT_W * OUT_H * 3 // 2, 0, 0
    try:
        for k in counts:
            buf = dec.stdout.read(size)
            if len(buf) < size: break
            got += 1
            for _ in range(k): enc.stdin.write(buf); written += 1
        enc.stdin.close()
    except BrokenPipeError: pass
    dec.stdout.close(); dec.wait(); enc.wait(); enclog.close()
    if enc.returncode or not os.path.exists(out) or got != len(pts) or written != n_out:
        die(4, f'the final encode failed: {got} of {len(pts)} pictures read, {written} of {n_out} frames written (see {work}/ffmpeg_encode.log)')

    # ---- what came out
    v = probe(out, 'stream=codec_name,profile,width,height,r_frame_rate,avg_frame_rate,nb_frames,duration,pix_fmt', 'v:0')['streams'][0]
    a = probe(out, 'stream=codec_name,sample_rate,channels,duration', 'a:0').get('streams', [])
    inside = [i for i, k in enumerate(counts) if 0 <= s[i] < n_out]
    lost = [i for i in inside if counts[i] == 0]
    again = []                                  # output frames that repeat the one before
    pos = 0
    for i, k in enumerate(counts):
        again += list(range(pos + 1, pos + k)); pos += k
    lead = max((s[i] - (pts[i] - (t_cut0 - t_v0)) * FPS for i in inside), default=0)
    rg = ranges(again)
    single = [r for r in rg if r[0] == r[1]]; longer = [r for r in rg if r[1] > r[0]]
    md5 = run([FFMPEG, '-hide_banner', '-v', 'error', '-i', out, '-map', '0:v:0', '-f', 'framemd5', '-']).stdout
    hashes = [l.rsplit(',', 1)[-1].strip() for l in md5.split('\n') if l and not l.startswith('#')]
    same = sum(1 for x, y in zip(hashes, hashes[1:]) if x == y)
    # the game's own log (seconds since its first line; the line that opens the trace was written at t_first)
    logtxt = open(os.path.join(work, 'log.txt'), errors='replace').read()
    m = re.search(r'^\s*([\d.]+) \[trace\] player updates to', logtxt, re.M)
    game_note, late_note = 'no timestamps in the log', ''
    if m:
        log0 = t_first - float(m.group(1))       # wall time of log second 0
        tv = lambda sec: log0 + sec - t_cut0     # log seconds -> seconds into the output
        cnt = [(tv(float(t)), int(n)) for t, n in re.findall(r'^\s*([\d.]+) \[metal\] t=[\d.]+ frame (\d+) ', logtxt, re.M)]
        cnt = [c for c in cnt if 0 <= c[0] <= dur]
        late = [(tv(float(t)), int(ms)) for t, ms in re.findall(r'^\s*([\d.]+) \[metal\] long frame: (\d+) ms', logtxt, re.M)]
        late = [l for l in late if 0 <= l[0] <= dur]
        if len(cnt) >= 2:
            (ta, na), (tb, nb) = cnt[0], cnt[-1]
            span_frames = round((tb - ta) * FPS)
            cap_in = sum(1 for i in inside if ta <= s[i] / FPS < tb)
            rep_in = sum(1 for f in again if ta <= f / FPS < tb)
            game_note = (f'between {ta:.2f} s and {tb:.2f} s of the output the game presented {nb - na} frames in {span_frames} slots; '
                         f'the output has {cap_in} different pictures and {rep_in} repeats there')
        late_note = (f'{len(late)} frames came {LATE_MS} ms or more after the one before'
                     + (': ' + ', '.join(f'{t:.2f} s ({ms} ms)' for t, ms in late[:40]) + (' ...' if len(late) > 40 else '') if late else ''))
    # every look the capture took (wincap's list): were any display refreshes inside the cut not looked at?
    looks_note = 'no list of looks'
    try:
        lk = [float(l.split()[0]) for l in open(capf + '.looks.txt') if l.strip()]
        first = next(float(l.split()[0]) for l in open(capf + '.looks.txt') if l.split()[1:] == ['1'])
        lk = [t - first for t in lk if t_cut0 - t_v0 <= t - first <= t_cut1 - t_v0]
        lg = [y - x for x, y in zip(lk, lk[1:])]
        period = statistics.median(lg)
        looks_note = (f'in the cut the looks are {period * 1000:.2f} ms apart (median) and {sum(1 for g in lg if g > 1.5 * period)} '
                      f'of {len(lg)} gaps are longer than one and a half times that')
    except (OSError, StopIteration, statistics.StatisticsError): pass
    rep = [
        f'output          {out}',
        f'video           {v["codec_name"]} ({v.get("profile")}), {v["width"]}x{v["height"]}, {v["pix_fmt"]}, frame rate {v["r_frame_rate"]} '
        f'(average {v["avg_frame_rate"]}), {v.get("nb_frames")} frames, {float(v["duration"]):.3f} s',
        'audio           ' + (f'{a[0]["codec_name"]}, {a[0]["sample_rate"]} Hz, {a[0]["channels"]} channels, {float(a[0]["duration"]):.3f} s; source: {audio_note}'
                              if a else 'none'),
        f'run             {n_upd} player updates over {t_last - t_first:.3f} s (pad script {pad_len} positions); ended: {how}',
        f'game\'s own log  {game_note}',
        f'                {late_note}',
        f'cut             from {t_first - t_cut0:.2f} s before the first player update to '
        + ('the last one' if t_kill is None else f'{t_cut1 - t_last:.2f} s after the last one (when the run was stopped)') + f': {n_out} frames = {dur:.3f} s',
        f'capture         {done["frames"]} pictures stored in all (the window was looked at {done["frames"] + done["repeats"]} times, at every display refresh; '
        f'{done["repeats"]} looks showed the picture already stored); {looks_note}; '
        f'pictures lost in the recorder: {done["encoder_not_ready"] + done["append_failed"]}',
        f'in the cut      {len(inside)} different pictures -> {n_out} frames; pictures left out: {len(lost)}; '
        f'frames repeating the one before: {len(again)} ({len(single)} single, and {len(longer)} stills of two or more'
        + (': ' + ', '.join(f'{(r[1]-r[0]+1)} frames at {r[0]/FPS:.2f} s' for r in longer[:10]) + (' ...' if len(longer) > 10 else '') if longer else '') + ')',
        f'                single repeats at: ' + (', '.join(f'{r[0]/FPS:.2f}' for r in single[:40]) + (' ...' if len(single) > 40 else '') + ' s' if single else 'none'),
        f'                furthest a picture sits after its own time: {lead:.2f} frames',
        f'output check    frames that decode identical to the one before: {same} of {len(hashes)}',
        f'work folder     {work}',
    ]
    print('\n'.join(rep))
    json.dump(dict(t_launch=t_launch, t_capture_first=t_v0, t_first_update=t_first, t_last_update=t_last, t_cut0=t_cut0,
                   t_cut1=t_cut1, frames=n_out, updates=n_upd, picture_times=[round(p, 4) for p in pts], frames_each=counts),
              open(os.path.join(work, 'timing.json'), 'w'))
    open(os.path.join(work, 'report.txt'), 'w').write('\n'.join(rep) + '\n')
    if env_get('KEEP_RAW') != '1':
        for f in (capf, capf + '.looks.txt'):
            if os.path.exists(f): os.remove(f)


if __name__ == '__main__':
    main()
