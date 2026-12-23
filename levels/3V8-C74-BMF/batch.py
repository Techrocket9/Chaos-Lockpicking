#!/usr/bin/env python3
"""Run many block choices for 3V8-C74-BMF through the recomp and keep a summary of each.

Usage (from the repo root):
  python3 -I levels/3V8-C74-BMF/batch.py <tag> <workers> singles            none, then each of the 38 blocks alone
  python3 -I levels/3V8-C74-BMF/batch.py <tag> <workers> random <count> [seed] [p]   each block hit with chance p (0.5)
  python3 -I levels/3V8-C74-BMF/batch.py <tag> <workers> file <list>        lines: name springs pswitches [pipe_b]
                                                                            (blocks as 4,7,22 or - for none)
Each run goes to extracted/levels/3V8-C74-BMF/runs/<tag>_<name>/ (pad, log, die.txt, live.bin from update 2190); its
summary is appended to extracted/levels/3V8-C74-BMF/batch/<tag>.jsonl. A run whose folder already has a summary.json
is not run again. Mario waits in front of pipe C to the end, so `count` is the most the choice can give.
Summary: springs, pswitches, count (deaths of Bob-ombs the game reported, which is what the counter shows), die (each
death: update, serial, profile, x, y in tiles, the death info's two kind words), para (the five parachute Bob-ombs at
update 4929, the last before the P-switch: serial, x, y in tiles, vx, vy in px), traj (their x, y every 30 updates
from 2280), lit2 (where lit Bob-ombs loaded on the second visit).
Importable: summarize(run folder) -> dict.
"""
import sys, os, json, random, subprocess, concurrent.futures as cf
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(H))   # this folder, the repo root
sys.path.insert(0, H); sys.path.insert(0, f'{P}/tools')
import make_pad
from read_live import records
L = f'{P}/extracted/levels/3V8-C74-BMF'
BOMB, BIG = 136, 137          # v3.0.3 actor profile ids (48 spring, 49 P-switch)
P_START = 4930                # the update on which the P-switch takes effect
def summarize(O):
    die = []
    for ln in open(f'{O}/die.txt'):
        v = ln.split()
        die.append([int(v[0]), int(v[1]), int(v[2]), round(float(v[3]) / 16, 3), round(float(v[4]) / 16, 3), int(v[5]), int(v[6])])
    para = {}; traj = {}; lit2 = []; seen = set()
    for pos, px, py, count, a in records(f'{O}/live.bin'):
        for r in a[a['prof'] == BOMB]:
            s = int(r['serial'])
            if s not in seen:
                seen.add(s)
                if pos < P_START and abs(float(r['y']) - 98 * 16) < 1: traj[s] = []
                elif pos > P_START: lit2.append([pos, s, round(float(r['x']) / 16, 3), round(float(r['y']) / 16, 3)])
            if s in traj:
                if pos >= 2280 and pos < P_START and pos % 30 == 0: traj[s].append([round(float(r['x']) / 16, 3), round(float(r['y']) / 16, 3)])
                if pos == P_START - 1: para[s] = [round(float(r['x']) / 16, 4), round(float(r['y']) / 16, 4), round(float(r['vx']), 4), round(float(r['vy']), 4)]
    return dict(count=sum(1 for d in die if d[2] in (BOMB, BIG)), die=die, para=para, traj=traj, lit2=lit2)
def one(job):
    tag, name, springs, pswitches, pipe_b = job; O = f'{L}/runs/{tag}_{name}'; os.makedirs(O, exist_ok=True)
    if not os.path.exists(f'{O}/summary.json'):
        open(f'{O}/in.pad', 'w').write(make_pad.build(springs, pswitches, pipe_b, None, 5800))
        env = dict(os.environ, TITLE_MOD=f'{L}/title_mod', LOCK_HIDE_TITLE='1', TRACE_LEN='0x240',
                   LOCK_LIVE_OUT=f'{O}/live.bin', LOCK_LIVE_FROM='2190', LOCK_DIE_OUT=f'{O}/die.txt')
        subprocess.run(['sh', f'{P}/recomp/run_course.sh', os.path.relpath(O, P), f'{O}/in.pad'], env=env,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try: out = summarize(O)
        except Exception as e: out = dict(error=repr(e))
        out = dict(name=f'{tag}_{name}', springs=springs, pswitches=pswitches, pipe_b=pipe_b, **out)
        if 'error' not in out: json.dump(out, open(f'{O}/summary.json', 'w'))
        for f in ('rng.bin', 'trace.bin', 'input.pad'):
            try: os.remove(f'{O}/{f}')
            except OSError: pass
        return out
    return None
def blocks(s): return [] if s == '-' else make_pad.blocks(s)
if __name__ == '__main__':
    tag, workers, mode = sys.argv[1], int(sys.argv[2]), sys.argv[3]; a = sys.argv[4:]
    if mode == 'singles':
        jobs = [(tag, 'none', [], [], 4940)] + [(tag, f's{k}', [k], [], 4940) for k in range(4, 23)] + [(tag, f'p{k}', [], [k], 4940) for k in range(4, 23)]
    elif mode == 'random':
        rnd = random.Random(int(a[1]) if len(a) > 1 else 1); p = float(a[2]) if len(a) > 2 else 0.5
        jobs = [(tag, f'r{i}', [k for k in range(4, 23) if rnd.random() < p], [k for k in range(4, 23) if rnd.random() < p], 4940) for i in range(int(a[0]))]
    elif mode == 'file':
        jobs = [(tag, v[0], blocks(v[1]), blocks(v[2]), int(v[3]) if len(v) > 3 else 4940) for v in (ln.split() for ln in open(a[0]) if ln.strip())]
    else: sys.exit(__doc__)
    os.makedirs(f'{L}/batch', exist_ok=True)
    with cf.ThreadPoolExecutor(workers) as ex, open(f'{L}/batch/{tag}.jsonl', 'a') as f:
        for out in ex.map(one, jobs):
            if out is None: continue
            f.write(json.dumps(out) + '\n'); f.flush()
            print(out['name'], out.get('count', out.get('error')), flush=True)
