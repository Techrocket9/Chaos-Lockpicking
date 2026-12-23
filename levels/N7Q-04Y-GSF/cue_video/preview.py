#!/usr/bin/env python3
"""Render single frames of a cue timeline to PNG without encoding anything (for looking at the design).

Usage: python3 -I levels/N7Q-04Y-GSF/cue_video/preview.py <render binary> <timeline.json> <out dir> <frame> [<frame> ...]
The source frames those output frames show are decoded from the recording and piped to the renderer.
"""
import json, os, subprocess, sys

P = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', '..'))   # the repo root
SRC = os.path.join(P, 'extracted/video/lock_hand_playable.mp4')


def main():
    exe, tlp, out = sys.argv[1], sys.argv[2], sys.argv[3]
    frames = sorted(int(a) for a in sys.argv[4:])
    tl = json.load(open(tlp))
    src = tl['src_frame']
    need = sorted({(src[f] if src else f) for f in frames})
    os.makedirs(out, exist_ok=True)
    sel = '+'.join(f'eq(n,{s})' for s in need)
    dec = subprocess.Popen(['nice', '-n', '10', 'ffmpeg', '-hide_banner', '-v', 'error', '-i', SRC, '-vf',
                            f"select='{sel}',scale=in_color_matrix=bt709:in_range=tv,format=bgra", '-fps_mode', 'passthrough',
                            '-f', 'rawvideo', '-pix_fmt', 'bgra', '-'], stdout=subprocess.PIPE)
    r = subprocess.run([exe, tlp, '--png', out, '--only', ','.join(map(str, frames)), '--src', ','.join(map(str, need))],
                       stdin=dec.stdout)
    dec.stdout.close(); dec.wait()
    sys.exit(r.returncode)


if __name__ == '__main__':
    main()
