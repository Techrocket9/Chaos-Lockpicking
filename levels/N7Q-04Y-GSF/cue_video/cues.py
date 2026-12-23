#!/usr/bin/env python3
"""Cue sheet, timelines and audio for the follow-along video, the play-along cut and the voice auditions.

Usage: .venv/bin/python -I levels/N7Q-04Y-GSF/cue_video/cues.py <work dir> [voice]        (voice: Daniel (default), Samantha, Moira, Karen)
Needs <work>/landings.json (landings.py). Writes, in <work>:
  timeline_follow.json, timeline_play.json   what the renderer (render.swift) draws, frame by frame
  follow_mix.wav, play_mix.wav               the finished soundtracks (48 kHz stereo, 32-bit float)
  audition_<voice>.wav                       the same 10 s of the follow-along mix in each audition voice
  cues.json                                  every planned tick and word, for verify.py
and the cue list extracted/video/lock_hand_follow_along_cues.txt.

Timing (all from the landing table; a landing is the first frame showing Mario on the resting note block):
  - Metronome: a tick whose attack starts on the landing frame's first sample (48000 / 60 = 800 samples a frame).
  - Voice: only when the next landing needs the other state, CUE_DELAY after the landing just past, on the word's
    measured onset (the first 2 ms with sound within 30 dB of the word's loudest). With a reaction of 0.2..0.4 s the
    hand moves 0.45..0.65 s after that landing: after its 7-update window (0.117 s) and before the next (1.0 s).
  - Play-along: landing k at k - PLAY_DELAY seconds, k = 0..159 (60 updates = 1 s on a 60 Hz console): the player
    starts playback as Mario first lands, typically 0.1..0.5 s late, so the cut assumes 0.30 s.
"""
import json, math, os, subprocess, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from voicemeasure import read_wav, measure   # noqa: E402

P = os.path.abspath(os.path.join(HERE, '..', '..', '..'))   # the repo root
REC = os.path.join(P, 'extracted/record/lock_hand_playable')
OUTDIR = os.path.join(P, 'extracted/video')
SR, FPS = 48000, 60
SPF = SR // FPS                    # 800 samples a frame
WINDOW = 7                         # updates the game reads DOWN for, from the landing on
CUE_DELAY = 0.25                   # word onset after the landing that ends the run before
RT = (0.2, 0.4)                    # reaction time allowed for, after the word starts
PLAY_DELAY = 0.30                  # play-along: landing 1 this long before playback starts
OPEN_DELAY = 0.40                  # follow-along: "Release" this long after the last pipe's entry starts
UP_DELAY = 0.50                    # "Up" this long after the counter reads 15/15
VOICES = {'Daniel': ('Daniel', 155), 'Samantha': ('Samantha', 155), 'Moira': ('Moira', 155), 'Karen': ('Karen', 155)}
WORDS = {'Down': 'Down.', 'Release': 'Release.', 'Up': 'Up.'}
TICK_HI, TICK_LO = 783.99, 392.00  # G5 for a bounce (DOWN released), G4 an octave lower for a duck (DOWN held)
AUDITION = 5                       # the audition clips: 10 s from 0.2 s before landing 5 (landings 5..14, five whole words)


# ------------------------------------------------------------------ small DSP helpers
def biquad_hp(x, f, q=0.7071):
    w = 2 * math.pi * f / SR; a = math.sin(w) / (2 * q); c = math.cos(w)
    b0, b1, b2 = (1 + c) / 2, -(1 + c), (1 + c) / 2
    a0, a1, a2 = 1 + a, -2 * c, 1 - a
    b0, b1, b2, a1, a2 = b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0
    y = np.zeros_like(x); x1 = x2 = y1 = y2 = 0.0
    for i in range(len(x)):
        v = b0 * x[i] + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2
        x2, x1, y2, y1 = x1, x[i], y1, v
        y[i] = v
    return y


def rcos(n):
    """raised-cosine ramp 0 -> 1 over n samples"""
    return 0.5 - 0.5 * np.cos(np.pi * np.arange(n) / max(n, 1))


def db(v): return 20 * math.log10(max(v, 1e-12))


# ------------------------------------------------------------------ the metronome
def tick(f0, accent=False, gain=1.0):
    """a soft marimba-like note: fundamental (160 ms decay), the bar's 4th partial (25 ms), a brief mallet partial
    (6 ms); 2.5 ms raised-cosine attack starting at sample 0, the tail faded to zero; on every tenth landing a
    fifth above is added at a third of the level"""
    n = int(0.50 * SR); t = np.arange(n) / SR
    y = np.sin(2 * np.pi * f0 * t) * np.exp(-t / 0.16)
    y += 0.22 * np.sin(2 * np.pi * 4.0 * f0 * t) * np.exp(-t / 0.025)
    y += 0.05 * np.sin(2 * np.pi * 9.2 * f0 * t) * np.exp(-t / 0.006)
    if accent: y += 0.34 * np.sin(2 * np.pi * 1.5 * f0 * t) * np.exp(-t / 0.22)
    a = int(0.0025 * SR); y[:a] *= rcos(a)
    r = int(0.06 * SR); y[-r:] *= rcos(r)[::-1]
    return gain * y / np.abs(y).max()


# ------------------------------------------------------------------ voice
def voice_clips(work, name):
    """say each word, measure it, trim around the sound, fade the ends, high-pass, level the voiced part;
    returns {word: (clip, onset sample inside the clip, measurement)}"""
    sv, rate = VOICES.get(name, (name, 155))       # (any installed voice works, e.g. an Enhanced or Premium one)
    os.makedirs(os.path.join(work, 'voice'), exist_ok=True)
    out = {}
    for w, text in WORDS.items():
        raw = os.path.join(work, 'voice', f'{name}_{w}.wav')
        subprocess.run(['say', '-v', sv, '-r', str(rate), '--file-format=WAVE', '--data-format=LEF32@48000', '-o', raw, text], check=True)
        x, r = read_wav(raw); assert r == SR
        m = measure(x, r)
        pre, post = int(0.010 * SR), int(0.060 * SR)
        s0 = max(0, int(round(m['onset'] * SR)) - pre)
        s1 = min(len(x), int(round(m['offset'] * SR)) + post)
        c = x[s0:s1].copy()
        on = int(round(m['onset'] * SR)) - s0
        c[:on] *= rcos(on)                     # (only the near-silence before the onset is faded)
        c[-post:] *= rcos(post)[::-1]
        c = biquad_hp(c, 80.0)
        mm = measure(c, SR)
        v = c / (10 ** (mm['rms_db'] / 20)) * 10 ** (-20 / 20)    # voiced RMS -20 dBFS
        v, red = limit(v, 10 ** ((-20 + 11) / 20))                 # peaks at most 11 dB over it
        out[w] = (v, on, dict(m, clip_onset=on / SR, clip_len=len(v) / SR, limiter_db=red))
    return out


def limit(x, thr, look=0.0015, release=0.06):
    """gentle look-ahead peak limiter: gain follows the peak envelope down at once (1.5 ms ahead of it) and comes back
    with a 60 ms time constant; returns the clip and the most gain reduction applied (dB)"""
    n = len(x); la = int(look * SR)
    pk = np.abs(x)
    env = np.array([pk[max(0, i - la):i + la + 1].max() for i in range(n)])
    need = np.minimum(1.0, thr / np.maximum(env, 1e-9))
    g = np.empty(n); cur = 1.0; a = math.exp(-1 / (release * SR))
    for i in range(n):
        cur = need[i] if need[i] < cur else need[i] + (cur - need[i]) * a
        g[i] = cur
    return x * g, db(g.min())


# ------------------------------------------------------------------ the game's own sound, evened out and ducked
def game_bed(n_samples):
    import struct
    ws = os.stat(os.path.join(REC, 'audio.wav'))
    frames = (ws.st_size - 44) // 8
    tj = json.load(open(os.path.join(REC, 'timing.json')))
    t_a0 = ws.st_mtime - frames / SR                  # as record_run.py: the WAV's last sample was written at its mtime
    a_ss = tj['t_cut0'] - t_a0                       # the WAV's position at the video's first frame
    with open(os.path.join(REC, 'audio.wav'), 'rb') as f:
        hdr = f.read(44); assert struct.unpack_from('<HH', hdr, 20) == (3, 2)
    x = np.fromfile(os.path.join(REC, 'audio.wav'), dtype='<f4', offset=44).reshape(-1, 2).astype(np.float64)
    s0 = int(round(a_ss * SR))
    b = x[s0:s0 + n_samples]
    assert len(b) == n_samples
    # slow automatic gain: 1 s RMS, gain to -36 dBFS RMS within -6..+9 dB, smoothed over about a second
    m = b.mean(axis=1)
    hop = SR // 10
    env = np.array([np.sqrt(np.mean(m[max(0, i - SR // 2):i + SR // 2] ** 2) + 1e-12) for i in range(0, n_samples, hop)])
    g = np.clip(10 ** (-36 / 20) / env, 10 ** (-6 / 20), 10 ** (9 / 20))
    k = np.ones(9) / 9
    g = np.convolve(np.pad(g, 4, mode='edge'), k, mode='valid')
    gs = np.interp(np.arange(n_samples), np.arange(len(g)) * hop, g)
    return b * gs[:, None], a_ss


def duck_env(n, spans, depth_db=-9.0, attack=0.03, release=0.25):
    """gain curve that lowers the bed by depth_db while the voice speaks (spans in samples), with known look-ahead"""
    g = np.ones(n)
    lo = 10 ** (depth_db / 20)
    for s, e in spans:
        a0 = max(0, s - int(attack * SR))
        g[a0:s] = np.minimum(g[a0:s], 1 - (1 - lo) * rcos(s - a0))
        g[s:e] = np.minimum(g[s:e], lo)
        r1 = min(n, e + int(release * SR))
        g[e:r1] = np.minimum(g[e:r1], lo + (1 - lo) * rcos(r1 - e))
    return g


# ------------------------------------------------------------------ the plan
def runs_of(ducks):
    out, k = [], 0
    while k < len(ducks):
        j = k
        while j < len(ducks) and ducks[j] == ducks[k]: j += 1
        out.append(dict(a=k, b=j - 1, duck=ducks[k] == '1', n=j - k)); k = j
    return out


def plan(L, mode):
    """the landings, runs and words of one timeline (times in seconds of that output)"""
    lands = L['landings']
    if mode == 'follow':
        t = [l['frame'] / FPS for l in lands]
        we = [l['win_end_frame'] / FPS for l in lands]
        frames = L['frames']
    else:
        t = [k - PLAY_DELAY for k in range(len(lands))]
        we = [x + WINDOW / FPS for x in t]
        frames = None
    ducks = ''.join('1' if l['duck'] else '0' for l in lands)
    runs = runs_of(ducks)
    words = []
    for j, r in enumerate(runs):
        if j == 0:
            if mode == 'follow':
                words.append(dict(word='Release', t=L['pipe_frame'] / FPS + OPEN_DELAY, run=0, kind='opening'))
            continue
        kp = r['a'] - 1
        words.append(dict(word='Down' if r['duck'] else 'Release', t=t[kp] + CUE_DELAY, run=j, kind='change', after=kp))
    if mode == 'follow':
        full = L['counter_full_frame'] / FPS
        ev = L['event_frame'] / FPS
    else:
        full = t[-1] + 10 / FPS                     # the counter reads 15/15 on record 10565 (landing 160 + 10)
        ev = t[-1] + 9 / FPS
    words.append(dict(word='Up', t=full + UP_DELAY, run=None, kind='finish'))
    return dict(t=t, win_end=we, ducks=ducks, runs=runs, words=words, counter_full=full, event=ev, frames=frames)


def margins(pl, w):
    k = w['after']
    early = (w['t'] + RT[0]) - pl['win_end'][k]
    late = pl['t'][k + 1] - (w['t'] + RT[1])
    return early, late


# ------------------------------------------------------------------ mixing
def place(buf, clip, at, gain=1.0):
    """add a mono clip to a stereo buffer from sample `at`"""
    e = min(len(buf), at + len(clip))
    if at < 0: clip, at = clip[-at:], 0
    buf[at:e, 0] += gain * clip[:e - at]; buf[at:e, 1] += gain * clip[:e - at]


def build_mix(pl, clips, n, bed=None, tick_db=-15.0, voice_db=-1.0):
    out = np.zeros((n, 2))
    ticks = []
    for k, tt in enumerate(pl['t']):
        s = int(round(tt * SR))
        if s < 0 or s >= n: continue
        duck = pl['ducks'][k] == '1'
        clip = tick(TICK_LO if duck else TICK_HI, accent=(k + 1) % 10 == 0, gain=10 ** ((tick_db + (1.5 if duck else 0)) / 20))
        place(out, clip, s)
        ticks.append(dict(k=k, sample=s, duck=duck, accent=(k + 1) % 10 == 0))
    spans, placed = [], []
    for w in pl['words']:
        clip, on, m = clips[w['word']]
        s = int(round(w['t'] * SR)) - on
        if s + on < 0 or s >= n: continue
        place(out, clip, s, 10 ** (voice_db / 20))
        spans.append((s + on, s + len(clip) - int(0.03 * SR)))
        placed.append(dict(w, onset_sample=s + on, clip_start=s, clip_len=len(clip)))
    if bed is not None:
        g = duck_env(n, spans)
        out += bed * g[:, None]
    return out, ticks, placed


def write_wav(path, x):
    import struct
    x = np.asarray(x, dtype='<f4')
    with open(path, 'wb') as f:
        data = x.tobytes()
        f.write(b'RIFF' + struct.pack('<I', 36 + len(data)) + b'WAVE')
        f.write(b'fmt ' + struct.pack('<IHHIIHH', 16, 3, 2, SR, SR * 8, 8, 32))
        f.write(b'data' + struct.pack('<I', len(data)) + data)


def loudness(path):
    """integrated loudness (LUFS) and true peak (dBTP) by ffmpeg's ebur128"""
    r = subprocess.run(['nice', '-n', '10', 'ffmpeg', '-hide_banner', '-nostats', '-i', path, '-af', 'ebur128=peak=true', '-f', 'null', '-'],
                       capture_output=True, text=True)
    tail = r.stderr[r.stderr.rfind('Summary:'):]
    I = float(tail.split('I:')[1].split('LUFS')[0]); tp = float(tail.split('Peak:')[1].split('dBFS')[0])
    return I, tp


def finish(path, x, target=-18.0, ceiling=-1.5):
    """scale to the target integrated loudness, keeping the true peak under the ceiling"""
    write_wav(path, x)
    I, tp = loudness(path)
    g = target - I
    if tp + g > ceiling: g = ceiling - tp
    x = x * 10 ** (g / 20)
    write_wav(path, x)
    I2, tp2 = loudness(path)
    return x, dict(lufs=I2, true_peak=tp2, gain_db=g, sample_peak_db=db(np.abs(x).max()))


# ------------------------------------------------------------------ timeline for the renderer
def timeline(L, pl, mode, ticks, words):
    lands = [dict(k=k, n=k + 1, t=pl['t'][k], win_end=pl['win_end'][k], duck=pl['ducks'][k] == '1') for k in range(len(pl['t']))]
    runs = []
    for j, r in enumerate(pl['runs']):
        w = next((x for x in words if x.get('run') == j), None)
        runs.append(dict(r, cue_t=(w['onset_sample'] / SR) if w else None, word=w['word'] if w else None))
    ev = dict(counter_full=pl['counter_full'], event=pl['event'],
              up_word=next(x['onset_sample'] / SR for x in words if x['word'] == 'Up'))
    if mode == 'follow':
        ev.update(pipe=L['pipe_frame'] / FPS, lock_visible=L['lock_first_frame'] / FPS, door_still=L['door_still_frame'] / FPS,
                  door_still_end=(L['door_still_frame'] + L['door_still_frames']) / FPS, goal=L['goal_first_frame'] / FPS,
                  hop=L['hop_frame'] / FPS, end=L['frames'] / FPS)
        src = None; n = L['frames']
    else:
        # output frame f (f >= 1) shows record 1033 + f (landing 1 = record 1015 at -PLAY_DELAY) while the lock lasts,
        # then the recording runs on from there (door, goal screen)
        rf = {int(r): f for r, f in L['lock_record_frames'].items()}
        r0 = L['landings'][0]['record'] + round(PLAY_DELAY * FPS)
        src = [rf[r0]]                          # frame 0: the hold screen (drawn over this)
        f = 1
        while (r0 + f) in rf:
            src.append(rf[r0 + f]); f += 1
        last = src[-1]
        while last + 1 < L['frames']:
            last += 1; src.append(last)
        n = len(src)
        door_out = next(i for i, s in enumerate(src) if s >= L['door_still_frame'])
        goal_out = next(i for i, s in enumerate(src) if s >= L['goal_first_frame'])
        hop_out = next(i for i, s in enumerate(src) if s >= L['hop_frame'])
        ev.update(pipe=None, lock_visible=0.0, door_still=door_out / FPS, door_still_end=(door_out + L['door_still_frames']) / FPS,
                  goal=goal_out / FPS, hop=hop_out / FPS, end=n / FPS)
    return dict(mode=mode, fps=FPS, frames=n, src_frame=src, landings=lands, runs=runs,
                words=[dict(word=w['word'], t=w['onset_sample'] / SR, kind=w['kind'], run=w.get('run')) for w in words],
                events=ev, play_delay=PLAY_DELAY if mode == 'play' else None)


# ------------------------------------------------------------------ the cue list
def cue_list(L, pf, pp, wf, wp, name, clips, mf, mp):
    lines = []
    A = lines.append
    A('Magikoopa lock (N7Q-04Y-GSF), hand-playable input: landing and cue list')
    A('')
    A('Follow-along: extracted/video/lock_hand_follow_along.mp4 (frames and times of that file, 60 fps; frame 0 = 0.000 s).')
    A(f'Play-along:   extracted/video/lock_hand_play_along.mp4 / .m4a (times after playback starts; landing 1 is placed '
      f'{PLAY_DELAY:.2f} s before that, i.e. the player presses play about {PLAY_DELAY:.2f} s after Mario first lands).')
    A('')
    A('A landing is the first frame showing Mario on the resting note block. The game reads DOWN on that update and the')
    A(f'next {WINDOW - 1} ({WINDOW} updates = {WINDOW / FPS:.3f} s): held on any of them = duck, released on all = bounce.')
    A(f'Metronome: a tick starts on every landing frame (G5 = bounce, G4 = duck, a fifth added on every tenth).')
    A(f'Voice ({name}, macOS say at {VOICES.get(name, (name, 155))[1]} words a minute): only where the next landing needs the other state,')
    A(f'with its measured onset {CUE_DELAY:.2f} s after the landing just past. "Margin before" = earliest hand movement')
    A(f'(onset + {RT[0]:.1f} s) minus the end of that landing\'s window; "margin after" = next landing minus the latest hand')
    A(f'movement (onset + {RT[1]:.1f} s). Play-along: the same margins less 0.25 s each side stay positive, so a start')
    A(f'0.25 s early or late is covered (see the last two columns).')
    A('Measured words (onset = first 2 ms within 30 dB of the word\'s loudest, inside the trimmed clip):')
    for w, (c, on, m) in clips.items():
        A(f'  {w:8s} sound {m["dur"]:.3f} s, onset {on / SR * 1000:.1f} ms into the clip; say put {m["onset"] * 1000:.1f} ms of near-silence '
          f'before it; f0 {m["f0"]:.0f} Hz ({m["f0_start"]:.0f} -> {m["f0_end"]:.0f}), peak {m["peak_db"]:.1f} dBFS raw')
    A('')
    A(f'Follow-along soundtrack: {mf["lufs"]:.1f} LUFS integrated, true peak {mf["true_peak"]:.1f} dBTP. '
      f'Play-along: {mp["lufs"]:.1f} LUFS, true peak {mp["true_peak"]:.1f} dBTP.')
    A('')
    A('  no.  input   follow frame  follow s   play s | cue after it   follow onset  margin before/after   play onset  '
      'before/after   with +-0.25 s')
    wf_after = {w['after']: w for w in wf if w['kind'] == 'change'}
    wp_after = {w['after']: w for w in wp if w['kind'] == 'change'}
    for k, l in enumerate(L['landings']):
        s = f'{k + 1:5d}  {"DUCK " if l["duck"] else "bounce"}  {l["frame"]:12d}  {pf["t"][k]:8.3f}  {pp["t"][k]:7.3f} |'
        if k in wf_after:
            a, b = wf_after[k], wp_after[k]
            e1, l1 = margins(pf, dict(a, t=a['onset_sample'] / SR))
            e2, l2 = margins(pp, dict(b, t=b['onset_sample'] / SR))
            s += (f' {a["word"]:8s} -> {k + 2:3d}  {a["onset_sample"] / SR:9.3f}    {e1:6.3f} / {l1:6.3f}    '
                  f'{b["onset_sample"] / SR:9.3f}  {e2:6.3f} / {l2:6.3f}  {e2 - 0.25:6.3f} / {l2 - 0.25:6.3f}')
        A(s)
    A('')
    for w in wf:
        if w['kind'] != 'change':
            A(f'follow-along: "{w["word"]}" ({w["kind"]}) at {w["onset_sample"] / SR:.3f} s')
    for w in wp:
        if w['kind'] != 'change':
            A(f'play-along:   "{w["word"]}" ({w["kind"]}) at {w["onset_sample"] / SR:.3f} s')
    A(f'follow-along: counter 15/15 from frame {L["counter_full_frame"]} ({L["counter_full_frame"] / FPS:.3f} s); '
      f'play-along: 15/15 expected at {pp["counter_full"]:.3f} s')
    return '\n'.join(lines) + '\n'


def main():
    work = sys.argv[1]
    name = sys.argv[2] if len(sys.argv) > 2 else 'Daniel'
    L = json.load(open(os.path.join(work, 'landings.json')))
    clips = {v: voice_clips(work, v) for v in dict.fromkeys(list(VOICES) + [name])}
    pf, pp = plan(L, 'follow'), plan(L, 'play')
    n_f = L['frames'] * SPF
    bed, a_ss = game_bed(n_f)
    mix_f, ticks_f, words_f = build_mix(pf, clips[name], n_f, bed)
    mix_f, mf = finish(os.path.join(work, 'follow_mix.wav'), mix_f)
    tl_f = timeline(L, pf, 'follow', ticks_f, words_f)
    # play-along: no game sound (the player's own console makes it)
    tl_p0 = timeline(L, pp, 'play', [], [dict(w, onset_sample=int(round(w['t'] * SR))) for w in pp['words'] if w['t'] >= 0])
    n_p = tl_p0['frames'] * SPF
    mix_p, ticks_p, words_p = build_mix(dict(pp, words=[w for w in pp['words'] if w['t'] >= 0]), clips[name], n_p, None)
    mix_p, mp = finish(os.path.join(work, 'play_mix.wav'), mix_p)
    tl_p = timeline(L, dict(pp, words=[w for w in pp['words'] if w['t'] >= 0]), 'play', ticks_p, words_p)
    # auditions: the same stretch of the follow-along mix in each voice, at the levels of the default mix
    a0 = int(round((pf['t'][AUDITION - 1] - 0.2) * SR)); a1 = a0 + 10 * SR
    gain = 10 ** (mf['gain_db'] / 20)
    aud = {}
    for v in VOICES:
        m, _, _ = build_mix(pf, clips[v], n_f, bed)
        seg = m[a0:a1] * gain
        r = int(0.02 * SR); seg[:r] *= rcos(r)[:, None]; seg[-r:] *= rcos(r)[::-1][:, None]
        write_wav(os.path.join(work, f'audition_{v}.wav'), seg)
        aud[v] = dict(start=a0 / SR, peak_db=db(np.abs(seg).max()))
    json.dump(tl_f, open(os.path.join(work, 'timeline_follow.json'), 'w'))
    json.dump(tl_p, open(os.path.join(work, 'timeline_play.json'), 'w'))
    json.dump(dict(voice=name, follow=dict(ticks=ticks_f, words=words_f, levels=mf, frames=L['frames']),
                   play=dict(ticks=ticks_p, words=words_p, levels=mp, frames=tl_p['frames']),
                   clips={v: {w: dict(c[2], onset_in_clip=c[1]) for w, c in clips[v].items()} for v in VOICES},
                   audition=aud, bed_wav_start=a_ss, cue_delay=CUE_DELAY, rt=RT, play_delay=PLAY_DELAY, window=WINDOW),
              open(os.path.join(work, 'cues.json'), 'w'), indent=1)
    txt = cue_list(L, pf, pp, words_f, words_p, name, clips[name], mf, mp)
    open(os.path.join(OUTDIR, 'lock_hand_follow_along_cues.txt'), 'w').write(txt)
    ch = [w for w in words_f if w['kind'] == 'change']
    mg = [margins(pf, dict(w, t=w['onset_sample'] / SR)) for w in ch]
    mgp = [margins(pp, dict(w, t=w['onset_sample'] / SR)) for w in words_p if w['kind'] == 'change']
    print(f'voice {name}; {len(ticks_f)} ticks and {len(words_f)} words in the follow-along ({len(ch)} changes); '
          f'{len(ticks_p)} ticks and {len(words_p)} words in the play-along')
    print(f'follow-along margins: before {min(m[0] for m in mg):.3f}..{max(m[0] for m in mg):.3f} s, '
          f'after {min(m[1] for m in mg):.3f}..{max(m[1] for m in mg):.3f} s')
    print(f'play-along margins: before {min(m[0] for m in mgp):.3f}, after {min(m[1] for m in mgp):.3f} s '
          f'(minus 0.25 s start error: {min(m[0] for m in mgp) - 0.25:.3f} / {min(m[1] for m in mgp) - 0.25:.3f})')
    print('levels follow', mf, 'play', mp)


if __name__ == '__main__':
    main()
