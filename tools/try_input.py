#!/usr/bin/env python3
"""Try one input of a level in the game and say what happened: what died, when, and where the counter ended.

Usage (repo root): .venv/bin/python -I tools/try_input.py <level ID> <name> <pad file> [options]
  --patch main:75:x=7,y=2   change an object in a copy of the course (tools/patch_course.py; repeatable): a shortcut past
                            a long walk, or a brick already gone. Without it the course is played as served.
  --warp 292:728.1:2656     move Mario before that update (LOCK_WARPS; px, 16 a tile; several with commas)
  --env K=V                 any other hook (LOCK_SCAN=..., LOCK_RNG_KICK=...; repeatable)
  --shots 120,880           screenshots at these updates
Prints one JSON line and appends it to extracted/levels/<ID>/tries.jsonl; the run is in extracted/levels/<ID>/runs/<name>/
(trace.bin, live.bin, die.txt, log.txt, input.pad). About 15 s to start, then 100 updates a second. A start that hangs
(it happens) is stopped after a minute and tried once more. One at a time.
The counter on the screen decides whether a level is cleared, not the list of deaths: 3V8-C74-BMF's win lists 23 and
counts 24. Look at a screenshot, or find the counter once with LOCK_SCAN and pass --env LOCK_COUNT_ADDR=<address>.
For many random inputs write levels/<ID>/<something>.py that makes the pad or the patches from an input and calls run();
run() returns the dict that is printed. Before trusting a shortcut, compare one shortcut run with one played run of the
same input: same(run_a, run_b, from_a, from_b) counts the updates on which every live actor is identical.
"""
import argparse, json, os, signal, subprocess, sys, time
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); sys.path.insert(0, f'{P}/tools')
import read_live
from smm2_names import prof
ROMFS = f'{P}/reference/smm2recomp/recomp/private/smm2/extracted/romfs'
def course_mod(level, patches):
    """The title mod to play: the level's own, or one made from a patched copy of the course."""
    E = f'{P}/extracted/levels/{level}'
    if not patches: return f'{E}/title_mod'
    V = f'{E}/variants'; os.makedirs(V, exist_ok=True); sh = lambda *a: subprocess.run([sys.executable, '-I', *a], check=True, stdout=subprocess.DEVNULL)
    sh(f'{P}/tools/patch_course.py', f'{P}/levels/{level}/course/course_data.decrypted.bin', f'{V}/try.bin', *patches)
    sh(f'{P}/tools/smm2_course_crypt.py', 'encrypt', f'{V}/try.bin', f'{V}/try.bcd')
    sh(f'{P}/tools/make_title_mod.py', ROMFS, f'{V}/try.bcd', f'{E}/title_mod_try'); return f'{E}/title_mod_try'
def run(level, name, pad, patches=(), warp=None, env=(), shots=None):
    R = f'{P}/extracted/levels/{level}/runs/{name}'; os.makedirs(R, exist_ok=True); mod = course_mod(level, patches)
    e = dict(os.environ, TITLE_MOD=mod, LOCK_HIDE_TITLE='1', LOCK_LIVE_OUT=f'{R}/live.bin', LOCK_DIE_OUT=f'{R}/die.txt', TRACE_LEN='0x240', **dict(kv.split('=', 1) for kv in env))
    if warp: e['LOCK_WARPS'] = warp
    text = open(pad).read().rstrip('\n') + '\n'; end = sum(int(l.split()[0]) for l in text.splitlines() if l[:1].isdigit())
    open(f'{R}/try.pad', 'w').write(text + '70 -\n')   # (live.bin is written out every 64 updates: without this the end is missing)
    for attempt in (1, 2):
        for f in ('live.bin', 'die.txt', 'trace.bin'):
            if os.path.exists(f'{R}/{f}'): os.remove(f'{R}/{f}')
        p = subprocess.Popen(['sh', f'{P}/recomp/run_course.sh', R, f'{R}/try.pad'] + ([shots] if shots else []), env=e, stdout=subprocess.DEVNULL, start_new_session=True)
        t = time.time()
        while p.poll() is None and (os.path.exists(f'{R}/trace.bin') or time.time() - t < 60): time.sleep(0.5)
        if p.poll() is not None: break
        os.killpg(p.pid, signal.SIGKILL); p.wait(); print('try_input: the game hung at its start', file=sys.stderr, flush=True); time.sleep(3)
    if not os.path.exists(f'{R}/live.bin'): sys.exit(f'try_input: no run came out; see {R}/log.txt')
    for n, px, py, count, a in read_live.records(f'{R}/live.bin'):
        if n >= end: break
    # die.txt: update, serial, profile, x, y, then the death's kind (lockhook.c); no file means that nothing died
    died = [l.split() for l in open(f'{R}/die.txt')] if os.path.exists(f'{R}/die.txt') else []
    deaths = [[int(d[0]), prof(int(d[2])), round(float(d[3]) / 16, 2), round(float(d[4]) / 16, 2)] for d in died]
    out = dict(name=name, updates=n, mario_tile=[round(px / 16, 2), round(py / 16, 2)], n_deaths=len(deaths), deaths=deaths, patches=list(patches), warp=warp)
    if count != 0xffffffff: out['counter'] = count
    open(f'{P}/extracted/levels/{level}/tries.jsonl', 'a').write(json.dumps(out) + '\n'); return out
def same(a, b, from_a=0, from_b=0):
    """Compare two run folders update by update from the given updates on: (updates equal in every live actor but Mario, updates compared)."""
    def rows(r, lo): return {n - lo: sorted((int(q['prof']), float(q['x']), float(q['y'])) for q in act if q['prof'] != 83) for n, _, _, _, act in read_live.records(f'{r}/live.bin') if n >= lo}
    A, B = rows(a, from_a), rows(b, from_b); k = A.keys() & B.keys(); return sum(A[i] == B[i] for i in k), len(k)
if __name__ == '__main__':
    q = argparse.ArgumentParser(usage=__doc__); q.add_argument('level'); q.add_argument('name'); q.add_argument('pad'); q.add_argument('--patch', action='append', default=[])
    q.add_argument('--warp'); q.add_argument('--env', action='append', default=[]); q.add_argument('--shots'); o = q.parse_args()
    print(json.dumps(run(o.level, o.name, o.pad, o.patch, o.warp, o.env, o.shots)))
