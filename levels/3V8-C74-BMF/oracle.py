#!/usr/bin/env python3
"""Reference trials from the game for 3V8-C74-BMF's simulator: one boot of the trial server, a few inputs, with
every live actor recorded after every update and, optionally, the raw memory of chosen actors.

Usage (repo root): .venv/bin/python -I levels/3V8-C74-BMF/oracle.py <tag> [options] <name> [<name> ...]
  <name>            a trial name as in search.py: 10 hex digits (springs for tile x 4..22 in bits 0..18, P-switches in
                    bits 19..37), optionally @k (random generator stepped k times) and ~mask (SKIPPABLE functions off)
  --dump IDS        also write <name>.mem: the first --len bytes (default 0x1000) of every live actor whose profile id
                    is in IDS (e.g. 136,28,48,49,70,36), after every update; read it with memtrace.py
  --from N --to N   updates to dump (default all, 2197..4946)
  --len N
  --fnprof ID       count the game functions entered inside that profile's updates (-1: any actor's); the counts go
                    to <folder>/fn<ID>.txt as "address count" lines. One trial name only.
  --env K=V         any other environment for the game (repeatable)
  --jobs N          trials at a time (default 2)
Output folder: extracted/levels/3V8-C74-BMF/runs/<tag>_trace/ (<name>.live, <name>.mem, results.json).
Only one of these should run at a time per session: each is a whole game instance (about 1.7 GB, one busy core
while booting, 45 s to the first trial). It runs at background priority (taskpolicy -c background, nice 19), so
it is slower than it could be: that is deliberate.
"""
import sys, os, json, argparse
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
import search
ap = argparse.ArgumentParser(); ap.add_argument('tag'); ap.add_argument('names', nargs='+')
ap.add_argument('--dump'); ap.add_argument('--from', dest='lo'); ap.add_argument('--to', dest='hi'); ap.add_argument('--len', default='0x1000')
ap.add_argument('--fnprof'); ap.add_argument('--env', action='append', default=[]); ap.add_argument('--jobs', type=int, default=2)
a = ap.parse_args()
d = f'{search.L}/runs/{a.tag}_trace'; search.local_dir(d)
env = {'LOCK_TRIAL_TRACE': d, 'LOCK_TRIAL_TILES': '', 'LOCK_TRIAL_SECONDS': '180', 'QOS': 'background', 'NICE': '19'}   # (somebody works on this machine: every experiment at background priority)
if a.dump: env.update(LOCK_TRIAL_DUMP=a.dump, LOCK_TRIAL_DUMP_LEN=a.len)
if a.lo: env['LOCK_TRIAL_DUMP_FROM'] = a.lo
if a.hi: env['LOCK_TRIAL_DUMP_TO'] = a.hi
if a.fnprof: env.update(LARECOMP_FNPROF='9000000:9000001', LOCK_TRIAL_FNPROF=a.fnprof, LARECOMP_FNPROF_OUT=f'{d}/fn{a.fnprof}.txt')
env.update(kv.split('=', 1) for kv in a.env)
pads = [f'0000000000@{900 + k}' for k in range(a.jobs + 1)] if not a.fnprof else []   # (a failed last child is only reported when later trials arrive)
srv = search.Server(a.tag, 1 if a.fnprof else a.jobs, extra=env)
srv.start(); res = srv.evaluate(a.names + pads, wait=120 + 60 * len(a.names)); srv.stop()
res = {n: res[n] for n in a.names}; json.dump(res, open(f'{d}/results.json', 'w'))
for n, r in res.items():
    if r is None: print(n, 'no result'); continue
    print(n, 'FAILED' if 'fail' in r else f"{r.get('ms')} ms, to update {r.get('end')}, Bob-omb deaths", [(x[0], round(x[3], 1), round(x[4], 1)) for x in r['die'] if x[2] == 136])
print('in', d)
