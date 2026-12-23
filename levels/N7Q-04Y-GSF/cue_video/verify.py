#!/usr/bin/env python3
"""Checks on the finished files (not on the plan): the follow-along video, the play-along video and its .m4a.

Usage: .venv/bin/python -I levels/N7Q-04Y-GSF/cue_video/verify.py <work dir>
Prints a report and writes <work>/verify.json and <work>/look/*.png (frames to look at). Exit status 1 if a check fails.

  streams  video and audio start together and are equally long; frame count; 60 fps
  audio    no clipping (sample peak, true peak), loudness; every tick found by matched filtering of the decoded audio
           and its onset compared with its landing frame; every word's onset found the same way and its margins
  picture  on every landing frame the now-line hit box is lit and on the frame before it is not; the now block and
           the lane under the now line show the landing's state (held / released), so the 160-landing sequence the
           graphics show is compared with hand_ducks.txt; the now block switches on the word's frame, not before;
           Mario's cell, the counter and the clock match the recording (the graphics never cover them)
"""
import json, os, subprocess, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import cues as C   # noqa: E402

P = os.path.abspath(os.path.join(HERE, '..', '..', '..'))   # the repo root
SRC = os.path.join(P, 'extracted/video/lock_hand_playable.mp4')
OUT = os.path.join(P, 'extracted/video')
SR, FPS, SPF = 48000, 60, 800
FF = ['nice', '-n', '10', 'ffmpeg', '-hide_banner', '-v', 'error']


def probe(path):
    r = subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'stream=index,codec_type,codec_name,start_time,duration,nb_frames,'
                        'r_frame_rate,sample_rate,channels,width,height,pix_fmt,color_space,duration_ts,time_base',
                        '-show_entries', 'format=duration,start_time', '-of', 'json', path], capture_output=True, text=True)
    return json.loads(r.stdout)


def audio(path):
    r = subprocess.run(FF + ['-i', path, '-map', '0:a:0', '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True)
    return np.frombuffer(r.stdout, '<f4').reshape(-1, 2).astype(np.float64)


def crops(path, boxes):
    """for every frame of the file, the given (w, h, x, y) crops as RGB arrays, streamed"""
    n = len(boxes); h = max(b[1] for b in boxes); w = sum(b[0] for b in boxes)
    graph = '[0:v]format=rgb24,split=%d' % n + ''.join(f'[s{i}]' for i in range(n)) + ';'
    graph += ''.join(f'[s{i}]crop={b[0]}:{b[1]}:{b[2]}:{b[3]},pad={b[0]}:{h}:0:0[c{i}];' for i, b in enumerate(boxes))
    graph += ''.join(f'[c{i}]' for i in range(n)) + f'hstack=inputs={n}[out]'
    cmd = FF + ['-i', path, '-filter_complex', graph, '-map', '[out]', '-fps_mode', 'passthrough', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-']
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    size = w * h * 3
    while True:
        b = p.stdout.read(size)
        if len(b) < size: break
        a = np.frombuffer(b, np.uint8).reshape(h, w, 3)
        out, x = [], 0
        for bw, bh, _, _ in boxes:
            out.append(a[:bh, x:x + bw]); x += bw
        yield out
    p.wait()


def find(sig, tmpl, at, span):
    """the lag (samples, relative to `at`) where tmpl best matches sig near at (normalised cross-correlation)"""
    lo, hi = max(0, at - span), min(len(sig) - len(tmpl), at + span)
    seg = sig[lo:hi + len(tmpl)]
    c = np.correlate(seg, tmpl, 'valid')
    e = np.sqrt(np.convolve(seg ** 2, np.ones(len(tmpl)), 'valid') + 1e-20)
    nc = c / (e * np.sqrt(np.sum(tmpl ** 2)))
    i = int(np.argmax(nc))
    # sub-sample: parabola through the peak
    if 0 < i < len(nc) - 1:
        a, b, cc = nc[i - 1], nc[i], nc[i + 1]
        d = 0.5 * (a - cc) / (a - 2 * b + cc) if (a - 2 * b + cc) else 0.0
    else: d = 0.0
    return lo + i + d - at, float(nc[i])


def acid(px): return px[1] > 175 and px[2] < 140 and px[0] > 150
def ember(px): return px[0] > 200 and 50 < px[1] < 150 and px[2] < 90


def check_video(name, path, tl, plan, words, ticks, clips, ducks, src_map, report, fails, look):
    rep = lambda s: report.append(f'[{name}] {s}')
    pr = probe(path)
    v = next(s for s in pr['streams'] if s['codec_type'] == 'video'); a = next(s for s in pr['streams'] if s['codec_type'] == 'audio')
    vd, ad = float(v['duration']), float(a['duration'])
    rep(f"streams: video {v['codec_name']} {v['width']}x{v['height']} {v['pix_fmt']} {v.get('color_space')} {v['r_frame_rate']} "
        f"{v['nb_frames']} frames, starts {float(v['start_time']):.6f} s, {vd:.6f} s; audio {a['codec_name']} {a['sample_rate']} Hz "
        f"{a['channels']} ch, starts {float(a['start_time']):.6f} s, {ad:.6f} s")
    if int(v['nb_frames']) != tl['frames']: fails.append(f'{name}: {v["nb_frames"]} frames, expected {tl["frames"]}')
    if abs(float(v['start_time']) - float(a['start_time'])) > 1e-3: fails.append(f'{name}: streams start apart')
    if abs(vd - ad) > 0.025: fails.append(f'{name}: video {vd:.4f} s and audio {ad:.4f} s differ')
    x = audio(path)
    m = x.mean(axis=1)
    peak = np.abs(x).max()
    I, tp = C.loudness(path)
    rep(f'audio: {len(x)} samples ({len(x) / SR:.4f} s), sample peak {20 * np.log10(peak):.2f} dBFS, true peak {tp:.1f} dBTP, '
        f'{I:.1f} LUFS integrated, samples at full scale: {int((np.abs(x) >= 0.9999).sum())}')
    if peak >= 0.9999 or tp > -1.0: fails.append(f'{name}: clipping (peak {peak:.4f}, true peak {tp:.2f})')
    # ticks
    errs = []
    tm = {}
    for tk in ticks:
        tmpl = C.tick(C.TICK_LO if tk['duck'] else C.TICK_HI, accent=tk['accent'])[:int(0.12 * SR)]
        ref = round(tl['landings'][tk['k']]['t'] * FPS) * SPF      # the landing frame's first sample
        assert ref == tk['sample'], (tk, ref)
        lag, nc = find(m, tmpl, ref, int(0.05 * SR))
        errs.append(lag); tm[tk['k']] = (lag, nc)
    errs = np.array(errs)
    rep(f'metronome: {len(errs)} ticks found; onset minus landing frame: {errs.min() / SR * 1000:+.3f} .. {errs.max() / SR * 1000:+.3f} ms '
        f'(largest |error| {np.abs(errs).max() / SR * 1000:.3f} ms); match quality {min(v[1] for v in tm.values()):.2f} .. '
        f'{max(v[1] for v in tm.values()):.2f}')
    if np.abs(errs).max() > 0.5 * SR / 1000: fails.append(f'{name}: a tick is {np.abs(errs).max() / SR * 1000:.2f} ms off its frame')
    # words
    wres, wfail = [], 0
    for w in words:
        clip, on, _ = clips[w['word']]
        tmpl = clip[on:on + int(0.25 * SR)]
        lag, nc = find(m, tmpl * 10 ** (-1 / 20), w['onset_sample'], int(0.08 * SR))
        onset = (w['onset_sample'] + lag) / SR
        r = dict(word=w['word'], kind=w['kind'], planned=w['onset_sample'] / SR, measured=onset, err_ms=lag / SR * 1000, match=nc)
        if w['kind'] == 'change':
            e1, l1 = C.margins(plan, dict(w, t=onset))
            r.update(before=e1, after=l1)
            if e1 <= 0 or l1 <= 0: wfail += 1
        wres.append(r)
    ch = [r for r in wres if r['kind'] == 'change']
    rep(f'voice: {len(wres)} words found ({len(ch)} changes); measured onset minus planned {min(r["err_ms"] for r in wres):+.3f} .. '
        f'{max(r["err_ms"] for r in wres):+.3f} ms; match {min(r["match"] for r in wres):.2f}..{max(r["match"] for r in wres):.2f}; '
        f'margins (reaction 0.2..0.4 s) before {min(r["before"] for r in ch):.3f} s, after {min(r["after"] for r in ch):.3f} s'
        + (f'; with a 0.25 s start error {min(r["before"] for r in ch) - 0.25:.3f} / {min(r["after"] for r in ch) - 0.25:.3f} s' if name == 'play-along' else ''))
    if wfail: fails.append(f'{name}: {wfail} words outside their window')
    # picture: one pass over the file. Per frame: the hit box's left edge (417, 1030), the now block (640, 228), the
    # lane just right of the now line (452, 1027); and Mario's cell, the counter and the clock, compared with the
    # recording's frame that this frame shows
    lf = [round(l['t'] * FPS) for l in tl['landings']]
    cuef = sorted({round(w['t'] * FPS) for w in tl['words'] if w['kind'] == 'change'})
    probes = [(1, 1, 417, 1030), (1, 1, 640, 228), (1, 1, 452, 1027)]
    # (the fourth region, x 1000..1300 y 600..800, is never drawn on: what re-encoding alone changes there is the baseline)
    regions = [(330, 340, 0, 740), (270, 86, 280, 30), (540, 86, 1320, 30), (300, 200, 1000, 600)]
    px = []
    mad = []
    src_it = crops(SRC, regions)
    src_pos, src_cur = -1, None
    for f, cs in enumerate(crops(path, probes + regions)):
        px.append([c[0, 0].astype(int) for c in cs[:3]])
        s_ = src_map[f] if src_map else f
        while src_pos < s_:
            src_cur = next(src_it); src_pos += 1
        if f == 0 and src_map: continue          # (the play-along's hold screen covers everything)
        if f % 4 == 0:
            mad.append([np.abs(a.astype(int) - b.astype(int)).mean() for a, b in zip(cs[3:], src_cur)])
    for _ in src_it: pass
    mad = np.array(mad)
    shown, bad_hit, bad_state = '', [], []
    for k, f in enumerate(lf):
        if f < 1: shown += '?'; continue
        if not acid(px[f][0]) or acid(px[f - 1][0]): bad_hit.append(k + 1)
        held_block, held_lane = ember(px[f][1]), ember(px[f][2])
        shown += '1' if held_block else '0'
        if held_block != (ducks[k] == '1') or held_lane != (ducks[k] == '1'): bad_state.append(k + 1)
    n_seen = len(lf) - shown.count('?')
    agree = sum(1 for d_, s_ in zip(ducks, shown) if s_ != '?' and d_ == s_)
    rep(f'graphics: the now-line hit box is lit on the landing frame and not on the frame before for {n_seen - len(bad_hit)} of '
        f'{n_seen} landings{" (failed: " + str(bad_hit[:10]) + ")" if bad_hit else ""}; held/released shown on the landing frames '
        f'(now block and lane) agrees with hand_ducks.txt on {n_seen - len(bad_state)} of {n_seen} (block alone: {agree})'
        + (' (failed: ' + str(bad_state[:10]) + ')' if bad_state else '') + ('; landing 1 is before the start' if '?' in shown else ''))
    if bad_hit or bad_state: fails.append(f'{name}: graphics wrong on landings {sorted(set(bad_hit + bad_state))[:10]}')
    bad_cue = []
    for w in tl['words']:
        if w['kind'] != 'change': continue
        f = round(w['t'] * FPS)
        if ember(px[f][1]) != (w['word'] == 'Down') or ember(px[f - 1][1]) == (w['word'] == 'Down'): bad_cue.append(f)
    rep(f'graphics: the now block switches on the word\'s own frame (and not the frame before) for {len(cuef) - len(bad_cue)} of {len(cuef)} words')
    if bad_cue: fails.append(f'{name}: now block switches off its word on frames {bad_cue[:10]}')
    got = len(mad)
    rep(f'graphics: over {got} frames (every 4th) the recording\'s pixels are unchanged in Mario\'s cell / the counter / '
        f'the clock to within mean |difference| {mad[:, 0].max():.2f} / {mad[:, 1].max():.2f} / {mad[:, 2].max():.2f} '
        f'(levels of 255, worst frame); a region never drawn on, re-encoded the same way, gives {mad[:, 3].max():.2f}')
    if mad[:, :3].max() > max(4.0, 1.5 * mad[:, 3].max()):
        fails.append(f'{name}: something covers the cell, counter or clock (max mean diff {mad[:, :3].max():.1f})')
    # frames to look at
    os.makedirs(look, exist_ok=True)
    sel = sorted(set(tl.get('_look', [])))
    if sel:
        graph = "select='" + '+'.join(f'eq(n,{f})' for f in sel) + "'"
        subprocess.run(FF + ['-y', '-i', path, '-vf', graph, '-fps_mode', 'passthrough', '-start_number', '0',
                             os.path.join(look, f'{name}_%02d.png')], check=True)
        rep('frames saved to look at: ' + ', '.join(f'{name}_{i:02d}.png = frame {f}' for i, f in enumerate(sel)))
    return dict(ticks_ms=(errs / SR * 1000).tolist(), words=wres, shown=shown, loudness=I, true_peak=tp,
                cover_mad=mad.max(axis=0).tolist(), video_s=vd, audio_s=ad)


def main():
    work = sys.argv[1]
    L = json.load(open(os.path.join(work, 'landings.json')))
    cj = json.load(open(os.path.join(work, 'cues.json')))
    ducks = ''.join(open(os.path.join(P, 'levels/N7Q-04Y-GSF/solutions/hand_ducks.txt')).read().split())
    report, fails = [], []
    la = [l['frame_a'] for l in L['landings']]; lb = [l['frame_b'] for l in L['landings']]
    d = [b - a for a, b in zip(la, lb)]
    report.append(f'[table] landing frames by timing (a) and by pictures (b) agree on {sum(x == 0 for x in d)} of 160; '
                  f'largest disagreement {max(abs(x) for x in d)} frames; the recording\'s posture agrees with hand_ducks.txt on '
                  f'{sum((l["crouch_seen"]) == (c == "1") for l, c in zip(L["landings"], ducks))} of 160')
    if max(abs(x) for x in d): fails.append('table: the two methods disagree')
    clips = C.voice_clips(os.path.join(work, 'verify_voice'), cj['voice'])
    res = {}
    for name, fn, tlf, key in (('follow-along', 'lock_hand_follow_along.mp4', 'timeline_follow.json', 'follow'),
                               ('play-along', 'lock_hand_play_along.mp4', 'timeline_play.json', 'play')):
        tl = json.load(open(os.path.join(work, tlf)))
        plan = C.plan(L, key)
        lf = [round(l['t'] * FPS) for l in tl['landings']]
        cue6 = round(next(w['t'] for w in tl['words'] if w['kind'] == 'change') * FPS)
        if key == 'follow':
            tl['_look'] = [lf[0] - 1, lf[0], cue6 - 1, cue6, lf[6], lf[159], L['counter_full_frame'] + 12, L['hop_frame'] - 20, 600, 1100]
        else:
            tl['_look'] = [0, 1, lf[1], cue6, lf[6], lf[159], lf[159] + 22, tl['frames'] - 300]
        res[name] = check_video(name, os.path.join(OUT, fn), tl, plan, cj[key]['words'], cj[key]['ticks'], clips, ducks,
                                tl['src_frame'], report, fails, os.path.join(work, 'look'))
    # the play-along audio file
    pa = os.path.join(OUT, 'lock_hand_play_along.m4a')
    pr = probe(pa)
    a = pr['streams'][0]
    x = audio(pa).mean(axis=1)
    errs = []
    for tk in cj['play']['ticks']:
        tmpl = C.tick(C.TICK_LO if tk['duck'] else C.TICK_HI, accent=tk['accent'])[:int(0.12 * SR)]
        lag, _ = find(x, tmpl, tk['sample'], int(0.05 * SR)); errs.append(lag)
    I, tp = C.loudness(pa)
    report.append(f'[play-along .m4a] {a["codec_name"]} {a["sample_rate"]} Hz, starts {float(a["start_time"]):.6f} s, '
                  f'{float(a["duration"]):.4f} s (the video\'s is {res["play-along"]["audio_s"]:.4f} s); ticks within '
                  f'{np.abs(errs).max() / SR * 1000:.3f} ms of their landings; {I:.1f} LUFS, true peak {tp:.1f} dBTP')
    if np.abs(errs).max() > 0.5 * SR / 1000 or tp > -1.0: fails.append('play-along m4a: ticks or level')
    for v in ('Daniel', 'Samantha', 'Moira', 'Karen'):
        p_ = os.path.join(OUT, f'lock_hand_follow_along_audition_{v}.m4a')
        pr = probe(p_)
        report.append(f'[audition {v}] {float(pr["streams"][0]["duration"]):.2f} s')
    print('\n'.join(report))
    print('ALL CHECKS PASS' if not fails else 'FAILED:\n  ' + '\n  '.join(fails))
    json.dump(dict(report=report, fails=fails, results=res), open(os.path.join(work, 'verify.json'), 'w'), indent=1)
    sys.exit(1 if fails else 0)


if __name__ == '__main__':
    main()
