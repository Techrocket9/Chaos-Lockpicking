#!/usr/bin/env python3
"""Run many duck patterns through the recomp in parallel and keep a small summary of each.

Usage (from the repo root): python3 -I levels/N7Q-04Y-GSF/batch.py <tag> <count> <workers> [rng seed]
Each run: random 170-bit pattern -> extracted/runs/<tag>_<i>/ ; the summary (bits, each Magikoopa's position every 10
updates from 9900, and the update at which each stops being a Magikoopa object) goes to extracted/batch/<tag>.jsonl and
the bulky logs are deleted.
"""
import sys, os, json, random, subprocess, concurrent.futures as cf, collections
import numpy as np
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(H))   # this folder, the repo root
sys.path.insert(0, H); sys.path.insert(0, f'{P}/tools')
from read_act import load
import gen_pad
def one(args):
    tag, i, bits = args; name = f'{tag}_{i}'; O = f'{P}/extracted/runs/{name}'; os.makedirs(O, exist_ok=True)
    open(f'{O}/in.pad', 'w').write(gen_pad.pad(bits, 10400))
    env = dict(os.environ, TITLE_MOD=f'{P}/extracted/title_mod', LOCK_WARP='232:184:322', TRACE_LEN='0x10', RECOMP_TRACE_DEREF='0,1')
    subprocess.run(['sh', f'{P}/recomp/run_course.sh', name, f'{O}/in.pad'], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        r = load(f'{O}/act.bin'); pos = r['pos']; a = r['a']
        vt0 = collections.Counter(a['vt'][0].tolist()).most_common(1)[0][0]
        dead = [int(pos[a['vt'][:, j] != vt0][0]) if (a['vt'][:, j] != vt0).any() else None for j in range(a.shape[1])]
        sel = (pos >= 9900) & (pos % 10 == 0)
        out = dict(name=name, bits=bits, first=int(pos[0]), last=int(pos[-1]), dead=dead, pos=pos[sel].tolist(),
                   x=np.round(a['x'][sel], 2).tolist(), y=np.round(a['y'][sel], 2).tolist())
    except Exception as e:
        out = dict(name=name, bits=bits, error=repr(e))
    for f in ('act.bin', 'rng.bin', 'trace.bin'):
        try: os.remove(f'{O}/{f}')
        except OSError: pass
    return out
if __name__ == '__main__':
    tag, count, workers = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    rnd = random.Random(int(sys.argv[4]) if len(sys.argv) > 4 else 1)
    jobs = [(tag, i, ''.join(rnd.choice('01') for _ in range(170))) for i in range(count)]
    os.makedirs(f'{P}/extracted/batch', exist_ok=True)
    with cf.ThreadPoolExecutor(workers) as ex, open(f'{P}/extracted/batch/{tag}.jsonl', 'a') as f:
        for out in ex.map(one, jobs):
            f.write(json.dumps(out) + '\n'); f.flush()
            print(out['name'], out.get('error') or f"last {out['last']} dead {[d for d in out['dead'] if d]}", flush=True)
