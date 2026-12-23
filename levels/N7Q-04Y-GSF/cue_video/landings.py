#!/usr/bin/env python3
"""The landing table: the output frame of each of the 160 note-block landings in the recording, found two ways.

Usage: .venv/bin/python -I levels/N7Q-04Y-GSF/cue_video/landings.py <work dir>
Reads  extracted/video/lock_hand_playable.mp4 and extracted/record/lock_hand_playable/ (timing.json, trace.bin, the
       file times of act.bin and trace.bin), levels/N7Q-04Y-GSF/solutions/hand_ducks.txt
Writes <work>/landings.json, prints the comparison.

Conventions. Trace record r is written at the entry of the player's update in game frame F_r and holds Mario's position
then (so: the result of the frame before). Landing k (k = 0..159) is the record r_k = 1015 + 60k at which Mario stands
on the resting note block (y = 16.0); record r_k + 1 shows the block's first dip. That is the moment the game's 7-update
duck window starts ("touches the note block on update 1015 + 60k"). The landing frame is the first output frame that
shows the picture of record r_k: Mario's feet on the block, the block not yet dipped.

(a) Timing. Inside one stretch of play each record is drawn as exactly one stored picture, so picture = record + c.
    trace.bin's last write (t_last) is the hook of record 11380 and act.bin's creation the hook of record 927, both on
    the wall clock the capture times are converted to. The picture of record r appears a fixed display delay after
    its hook. The delay is measured in the goal-screen stretch (after the door), where c is fixed by Mario's first hop
    (record 11126: he rises 19 px in one picture). It is carried into the lock through the two hook times, which gives
    c for the lock without looking at any picture there. Landing k's frame is then the first frame of picture r_k + c
    (timing.json's frames_each says how many frames each picture got, so the recorder's repeated frames are counted).
(b) Pictures. The note block's vertical offset is measured in every frame of the lock by matching the resting block
    (the per-pixel median of the block's region over the whole lock); a landing is the last resting picture before an
    offset of 18 px (3.66 world px x 5), and its frame is the first frame showing that picture. Mario's posture in the
    dip (crouched or upright) is read too and compared with hand_ducks.txt.
"""
import shutil, json, os, struct, subprocess, sys
import numpy as np

P = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))   # the repo root
SRC = os.path.join(P, 'extracted/video/lock_hand_playable.mp4')
REC = os.path.join(P, 'extracted/record/lock_hand_playable')
DUCKS = os.path.join(P, 'levels/N7Q-04Y-GSF/solutions/hand_ducks.txt')
FFMPEG = shutil.which('ffmpeg') or '/opt/homebrew/bin/ffmpeg'
FIRST_CONTACT, PERIOD, N_LAND = 1015, 60, 160
ARRIVAL_REC = 927          # first record in the lock's area (act.bin's first record)
LAST_REC = 11380           # trace.bin's last record
EVENT = 10564              # the switch (update numbering of make_duck_pad.py)
DIP = [16.0 - y for y in (16.0, 12.34, 9.32, 6.94, 5.2, 4.1, 3.64, 3.82, 5.62, 7.377, 9.091, 10.762, 12.39, 16.0)]


def trace():
    d = open(os.path.join(REC, 'trace.bin'), 'rb').read()
    rs = 24 + 0x240 + 4 + 12 + 0x200
    n = len(d) // rs
    idx = np.zeros(n, int); btn = np.zeros(n, np.uint32); x = np.zeros(n); y = np.zeros(n)
    for i in range(n):
        o = i * rs
        m, ii, _a, b, ln = struct.unpack_from('<IiQIi', d, o)
        assert m == 0x31435254 and ln == 0x240 and ii == i
        btn[i] = b
        x[i], y[i] = struct.unpack_from('<ff', d, o + 24 + 0x230)
    return btn, x, y


def frames(first, last, crop, gray=False):
    """yield (frame number, array) for output frames first..last of the source, cropped (w, h, x, y), streamed"""
    w, h, cx, cy = crop
    pix = 'gray' if gray else 'rgb24'
    ch = 1 if gray else 3
    cmd = ['nice', '-n', '10', FFMPEG, '-hide_banner', '-v', 'error', '-i', SRC, '-vf',
           f"select='between(n,{first},{last})',crop={w}:{h}:{cx}:{cy}", '-fps_mode', 'passthrough',
           '-f', 'rawvideo', '-pix_fmt', pix, '-']
    p = subprocess.Popen(cmd, stdout=subprocess.PIPE)
    size = w * h * ch
    n = first
    while True:
        b = p.stdout.read(size)
        if len(b) < size: break
        a = np.frombuffer(b, np.uint8).reshape(h, w) if gray else np.frombuffer(b, np.uint8).reshape(h, w, 3)
        yield n, a
        n += 1
    p.wait()
    assert n == last + 1, f'decoded {n - first} of {last - first + 1} frames'


def main():
    work = sys.argv[1]
    os.makedirs(work, exist_ok=True)
    tj = json.load(open(os.path.join(REC, 'timing.json')))
    pt = np.array(tj['picture_times']); fe = np.array(tj['frames_each'])
    start = np.concatenate([[0], np.cumsum(fe)[:-1]])          # first output frame of each picture
    n_out = int(fe.sum()); assert n_out == tj['frames']
    pic_of_frame = np.repeat(np.arange(len(fe)), fe)
    abs_t = tj['t_capture_first'] + pt
    t_last = os.stat(os.path.join(REC, 'trace.bin')).st_mtime
    t_act = os.stat(os.path.join(REC, 'act.bin')).st_birthtime
    assert abs(t_last - tj['t_last_update']) < 1e-3
    act0 = struct.unpack_from('<q', open(os.path.join(REC, 'act.bin'), 'rb').read(8))[0]
    assert act0 == ARRIVAL_REC, act0
    ducks = ''.join(open(DUCKS).read().split()); assert len(ducks) == N_LAND
    btn, x, y = trace()
    rep = []

    # ---------------- the trace: every landing record, the stretches, the hop
    rk = [FIRST_CONTACT + PERIOD * k for k in range(N_LAND)]
    bad = [k for k, r in enumerate(rk) if not (y[r] == 16.0 and y[r - 1] > 16.0 and abs(16.0 - y[r + 1] - DIP[1]) < 0.01)]
    assert not bad, f'landings without the contact pattern in the trace: {bad}'
    jumps = [r for r in range(1, len(x)) if abs(x[r] - x[r - 1]) > 20 or abs(y[r] - y[r - 1]) > 20]
    assert ARRIVAL_REC in jumps
    door_rec = min(r for r in jumps if r > ARRIVAL_REC)          # first record at the far door
    left0 = min(r for r in range(door_rec, len(x)) if x[r] < x[r - 1] - 0.05)
    hop_rec = min(r for r in range(left0, len(y)) if y[r] > y[r - 1] + 1.0)
    rep.append(f'trace: {len(x)} records; all {N_LAND} landings at record 1015 + 60k (y 16.0, next 12.34); '
               f'arrival {ARRIVAL_REC}, door {door_rec}, first hop {hop_rec}')

    # ---------------- (a) timing
    # the frame period: from the lock's capture times
    lock_pics = np.arange(1568, 3440)
    T = np.polyfit(lock_pics, abs_t[lock_pics], 1)[0]
    # the stretches: stills (a picture held >= 30 frames) separate them
    stills = [i for i in range(len(fe)) if fe[i] >= 30]
    lock_first_pic = stills[-2] + 1      # first picture after the last pipe's black still
    door_still = stills[-1]              # the door's black still
    goal_first_pic = door_still + 1
    last_pic_in_cut = int(np.max(np.where(fe > 0)[0]))
    # calibration of c in the goal stretch: the first picture in which Mario has risen (the hop)
    f_lo, f_hi = int(start[goal_first_pic]), n_out - 1
    tops = {}
    for f, a in frames(f_lo, f_hi, (300, 260, 1250, 600)):
        a = a.astype(int)
        red = (a[:, :, 0] > 170) & (a[:, :, 1] < 70) & (a[:, :, 2] < 70)
        ys = np.where(red.sum(axis=1) > 2)[0]
        tops[f] = 600 + ys.min() if len(ys) and red.sum() > 150 else None
    hop_frame = None
    for f in range(f_lo + 1, f_hi + 1):
        if tops.get(f) is not None and tops.get(f - 1) is not None and tops[f] < tops[f - 1] - 10:
            hop_frame = f; break
    assert hop_frame is not None, 'hop not found'
    hop_pic = int(pic_of_frame[hop_frame]); assert start[hop_pic] == hop_frame
    c_end = hop_pic - hop_rec
    end_pics = np.arange(goal_first_pic + 5, len(fe))
    lat = abs_t[end_pics] - (t_last - (LAST_REC - (end_pics - c_end)) * T)
    # The game's 60 pictures a second land on a 120 Hz display, so a picture appears either on time or one or two
    # refreshes (8.3 ms) late; the heavier lock scene makes late ones more common. The on-time delay is the same
    # pipeline in both stretches, so it is matched: the shortest delays (1st percentile) in the goal stretch against
    # the shortest in the lock (the top of the per-picture estimate of c; 99th percentile).
    L_on = float(np.percentile(lat, 1))
    est = lock_pics - ARRIVAL_REC - (abs_t[lock_pics] - t_act - L_on) / T
    est_on = float(np.percentile(est, 99))
    c_lock = int(round(est_on))
    frac = est_on - c_lock
    late = np.round((abs_t[lock_pics] - (t_act + (lock_pics - c_lock - ARRIVAL_REC) * T) - L_on) / (T / 2)).astype(int)
    rep.append(f'(a) frame period {T * 1000:.4f} ms; goal stretch: hop record {hop_rec} is picture {hop_pic} (frame {hop_frame}), '
               f'c = {c_end}; a picture appears {L_on * 1000:.1f} ms after its record\'s hook when on time (1st percentile; '
               f'median {np.median(lat) * 1000:.1f} ms)')
    rep.append(f'(a) lock: from the hook of record {ARRIVAL_REC} (act.bin created) and that on-time delay, picture = record + '
               f'{est_on:.3f} -> c = {c_lock} ({frac:+.3f} picture off); with that c the lock\'s pictures are '
               + ', '.join(f'{(late == v).sum()} {"on time" if v == 0 else f"{v} refresh(es) late"}' for v in sorted(set(late)) if (late == v).sum()))
    pa = [r + c_lock for r in rk]
    fa = [int(start[p]) for p in pa]

    # ---------------- (b) pictures
    f0, f1 = int(start[lock_first_pic]), int(start[door_still]) - 1
    BX, BY, BW, BH = 60, 860, 140, 220                          # crop: block and Mario's cell
    TOP = 1004 - BY                                           # block rows used, from 1004 (4 px below its top) down
    blk = []                                                 # gray block region per frame
    captop = []                                              # highest row of Mario's red cap above the block's bottom
    same = []                                                # the frame shows the same picture as the one before
    prev = None
    for f, a in frames(f0, f1, (BW, BH, BX, BY)):
        g = a.astype(np.float32).mean(axis=2)
        blk.append(g[TOP:, 24:96].copy())                     # x 84..156
        m = a[:, 10:110].astype(int)                          # x 70..170, y 860..1080
        red = (m[:, :, 0] > 150) & (m[:, :, 1] < 80) & (m[:, :, 2] < 110)
        ys = np.where(red.sum(axis=1) > 3)[0]
        captop.append(int(ys.min()) if len(ys) else -1)
        same.append(prev is not None and float(np.abs(g - prev).mean()) < 1.0)
        prev = g
    blk = np.array(blk); nb = len(blk); same = np.array(same); captop = np.array(captop)
    tmpl = np.median(blk, axis=0)
    hb = tmpl.shape[0]
    shifts = np.zeros(nb, int); rest_err = np.zeros(nb)
    for i in range(nb):
        best = None
        for s in range(0, hb - 16):
            e = np.abs(blk[i, s:, :] - tmpl[:hb - s, :]).mean()
            if best is None or e < best[0]: best = (e, s)
        shifts[i] = best[1]; rest_err[i] = np.abs(blk[i] - tmpl).mean()
    np.savez(os.path.join(work, 'dips.npz'), f0=f0, shifts=shifts, rest_err=rest_err, same=same, captop=captop)
    onsets = [i for i in range(1, nb) if shifts[i - 1] <= 2 and shifts[i] >= 12]
    lb = []
    for i in onsets[:N_LAND]:
        c = i - 1
        while c > 0 and same[c]: c -= 1
        lb.append(c)
    assert len(lb) == N_LAND, f'{len(onsets)} dips found'
    fb = [f0 + c for c in lb]
    # the dip profile after each landing (first two distinct pictures) and Mario's posture
    prof_bad, posture = [], []
    for k, c in enumerate(lb):
        seq, j = [], c + 1                        # the block's offset in the next 14 distinct pictures
        while len(seq) < 14 and j < nb:
            if not same[j]: seq.append(int(shifts[j]))
            j += 1
        # first two dip pictures 18 and 33 px down, within 4 px (the deeper ones are partly below the frame), at rest again on
        # the 13th (record r_k + 13: y back to 16.0) and not before
        if not (abs(seq[0] - DIP[1] * 5) <= 4 and abs(seq[1] - DIP[2] * 5) <= 4 and seq[11] > 2 and seq[12] <= 2):
            prof_bad.append((k, seq))
        # posture: highest row of Mario's red cap in the dip pictures (crouched Mario is ~35 px lower)
        hs = [captop[j] - shifts[j] for j in range(c + 2, c + 9) if captop[j] >= 0]   # cap top against the block's top
        posture.append(float(np.median(hs)) if hs else None)
    hv = np.array([h for h in posture if h is not None])
    thr = (np.percentile(hv, 10) + np.percentile(hv, 90)) / 2
    seen = ''.join('1' if (h is not None and h > thr) else '0' for h in posture)
    rep.append(f'(b) {len(onsets)} dips in frames {f0}..{f1}; first 160 taken; dip profile off on {len(prof_bad)} '
               f'landings {prof_bad[:5]}; crouch threshold {thr:.1f} px; posture matches hand_ducks.txt on '
               f'{sum(a == b for a, b in zip(seen, ducks))} of {N_LAND}')

    # ---------------- compare
    diff = [b - a for a, b in zip(fa, fb)]
    rep.append(f'compare: (b) - (a) frames: min {min(diff)} max {max(diff)}; equal on {sum(d == 0 for d in diff)} of {N_LAND}')
    drift = [fb[k] - fb[0] - PERIOD * k for k in range(N_LAND)]
    rep.append(f'frames between landings: ' + ', '.join(f'{v}' for v in sorted(set(np.diff(fb)))) +
               f'; drift against an even 60-frame grid: 0..{max(drift)} frames')
    pb = [int(pic_of_frame[f]) for f in fb]
    rep.append('pictures between landings (b): ' + ', '.join(str(v) for v in sorted(set(np.diff(pb)))))

    # ---------------- other moments used by the graphics (from pictures)
    # the last pipe: Mario sinks 0.75 world px (3.75 screen px) per record from record 867 on; DOWN is in record 865's
    # buttons and record 866 centres him on the pipe. The pipe entry frame is the first frame of record 866's picture.
    ps = int(start[stills[-2]])
    tops = []
    for f, a in frames(ps - 150, ps - 1, (180, 290, 150, 400)):
        a = a.astype(int)
        red = (a[:, :, 0] > 150) & (a[:, :, 1] < 70) & (a[:, :, 2] < 90)
        ys = np.where(red.sum(axis=1) > 3)[0]
        tops.append((f, int(ys.min()) + 400 if len(ys) else None))
    sink = None
    for i in range(1, len(tops) - 6):
        run = [tops[i + j][1] for j in range(-1, 6)]
        if None in run: continue
        steps = [b - a for a, b in zip(run, run[1:])]
        if all(2 <= s <= 6 or s == 0 for s in steps) and steps[0] >= 2 and sum(s >= 2 for s in steps) >= 4:
            sink = tops[i][0]; break
    assert sink is not None, 'pipe entry not found'
    pipe_frame = int(start[pic_of_frame[sink] - 1])
    rep.append(f'last pipe: Mario first sinks in frame {sink}; record 866 (entry) is shown from frame {pipe_frame}')
    # the counter: the frame at which it changes from 0/15 (white digits, top left)
    ev_frame = int(start[EVENT + c_lock])
    masks = [(f, (a.min(axis=2) > 215)) for f, a in frames(ev_frame - 20, ev_frame + 40, (150, 50, 385, 48))]
    ref = masks[0][1]
    full = next(f for f, m in masks if (m != ref).mean() > 0.05)
    rep.append(f'counter: reads 0/15 until frame {full - 1}, 15/15 from frame {full} (event record {EVENT} is shown from frame {ev_frame})')
    out = dict(
        source=SRC, frames=n_out, fps=60, c_lock=c_lock, c_end=c_end, frame_period_ms=T * 1000, display_delay_ms=L_on * 1000,
        lock_first_frame=f0, lock_last_frame=f1, door_still_frame=int(start[door_still]), door_still_frames=int(fe[door_still]),
        last_pipe_still_frame=int(start[stills[-2]]), last_pipe_still_frames=int(fe[stills[-2]]),
        event_record=EVENT, event_frame=ev_frame, counter_full_frame=full, pipe_frame=pipe_frame, pipe_sink_frame=sink,
        hop_record=hop_rec, hop_frame=hop_frame,
        door_record=door_rec, goal_first_frame=int(start[goal_first_pic]), last_pic_in_cut=last_pic_in_cut,
        landings=[dict(k=k, n=k + 1, record=rk[k], duck=ducks[k] == '1', frame=fb[k], frame_a=fa[k], frame_b=fb[k],
                       picture=pb[k], picture_a=pa[k], crouch_seen=seen[k] == '1', cap_top=posture[k],
                       win_end_frame=int(start[pb[k] + 7]))
                  for k in range(N_LAND)],
        # record -> first frame of its picture, for the lock stretch (used to place other moments and to retime)
        lock_record_frames={str(r): int(start[r + c_lock]) for r in range(lock_first_pic - c_lock, door_still - c_lock)},
        report=rep)
    json.dump(out, open(os.path.join(work, 'landings.json'), 'w'), indent=1)
    print('\n'.join(rep))
    ok = min(diff) == max(diff) == 0 and not prof_bad and seen == ducks
    print('ALL CHECKS PASS' if ok else 'CHECKS FAILED')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
