#!/usr/bin/env python3
"""Search block choices for 3V8-C74-BMF with the recomp's trial loop (recomp/run_trials.sh, LOCK_TRIALS).

Usage (from the repo root): python3 -I levels/3V8-C74-BMF/search.py <tag> [jobs=9] [hours=8] [seed=1] [enum:K]
One hidden game instance boots, stops at update 2,196 with all 38 blocks hit, and forks a child per trial; a trial is
the chamber from there to update 4,946 for one choice of blocks (about 3 s of one core). Results are appended to
extracted/levels/3V8-C74-BMF/batch/<tag>.trials.jsonl (name = 10 hex digits: springs for tile x 4..22 in bits 0..18,
P-switches in bits 19..37; "@k" = the gameplay random generator stepped k times first). A choice whose trial opens the
lock is appended to batch/<tag>.wins.txt. Everything already in the trials file is read back at the start.

With enum:K the proposals are instead every choice of at most K blocks, fewest first (K = 4: 83,031 choices), and the
run ends when they are done.

A trial opens the lock when the five parachute Bob-ombs are all dead by update 4,930 and the tiles within two grid
steps of their centres include all 13 lit-Bob-omb tiles (README, "The lock"). Fitness for the search is the number of
those tiles freed, minus 3 if a Bob-omb died where it frees none (that choice can no longer win; the trial stops there).
Six proposals in ten are fresh random choices (each block hit with a chance drawn from 0.06 to 0.25); the rest are one-
and two-block changes and crosses of the best 60. (A one-block change keeps a Bob-omb's death in about 2% of cases,
so this is close to plain sampling.) About 2.5% of trials differ from a real run of the same choice, so a win here is a candidate to confirm with
`batch.py` (a full run), not a result.
Importable: Server (start, evaluate), score(result).
"""
import sys, os, json, random, subprocess, time, signal
H = os.path.dirname(os.path.abspath(__file__)); P = os.path.dirname(os.path.dirname(H))
sys.path.insert(0, H)
import make_pad
L = f'{P}/extracted/levels/3V8-C74-BMF'
LIT = [(3, 88), (5, 90), (4, 91), (4, 93), (4, 95), (5, 96), (7, 96), (9, 96), (18, 84), (18, 86), (18, 88), (19, 86), (23, 86)]
def bits(m, lo): return ''.join('1' if m >> (lo + i) & 1 else '0' for i in range(19))
def blocks(m): return [4 + i for i in range(19) if m >> i & 1], [4 + i for i in range(19) if m >> (19 + i) & 1]
def score(r):
    """-> (fitness, deaths, freed tiles, win) for one trial result"""
    cs = [(int(d[3] // 16), int((d[4] + 8) // 16)) for d in r['die'] if d[2] == 136 and 2300 < d[0] <= 4930]
    cover = [{t for t in LIT if abs(t[0] - c[0]) + abs(t[1] - c[1]) <= 2} for c in cs]
    freed = set().union(*cover) if cover else set()
    wasted = any(not c for c in cover)
    return len(freed) - (3 if wasted else 0), len(cs), sorted(freed), len(cs) == 5 and len(freed) == 13
def local_dir(d):
    """A run folder on this disk. One that is a symbolic link (old runs moved to another volume) is replaced by a new
    empty folder: a network share cannot hold the trial server's pipe and may be unmounted. The old files stay."""
    if os.path.islink(d): os.remove(d)
    os.makedirs(d, exist_ok=True)
class Server:
    def __init__(self, tag, jobs, extra=None):                 # extra: more environment for the game (e.g. LOCK_TRIAL_TRACE)
        self.tag, self.jobs, self.extra = tag, jobs, dict(extra or {}); self.out = f'{L}/batch/{tag}.trials.jsonl'; self.run = f'{L}/runs/{tag}_server'
        local_dir(self.run); os.makedirs(f'{L}/batch', exist_ok=True)
        self.fifo = f'{self.run}/trials.fifo'; self.proc = None; self.w = None; self.offset = os.path.getsize(self.out) if os.path.exists(self.out) else 0
    def start(self):
        if os.path.exists(self.fifo): os.remove(self.fifo)
        os.mkfifo(self.fifo)
        open(f'{self.run}/allhit.pad', 'w').write(make_pad.build(range(4, 23), range(4, 23), None, None, 2400))
        for attempt in range(5):
            env = dict(os.environ, TITLE_MOD=f'{L}/title_mod', QOS=os.environ.get('QOS', 'none'), NICE=os.environ.get('NICE', '5'),
                       LOCK_TRIAL_TILES=' '.join(f'{x},{y}' for x, y in LIT), LOCK_TRIAL_SECONDS='45')
            env.update(self.extra)
            self.proc = subprocess.Popen(['sh', f'{P}/recomp/run_trials.sh', self.run, f'{self.run}/allhit.pad', self.fifo, self.out, str(self.jobs)],
                                         env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, start_new_session=True)
            t0 = time.time(); fd = None
            while fd is None and time.time() - t0 < 240:      # the game opens the pipe to read at the snapshot frame
                try: fd = os.open(self.fifo, os.O_WRONLY | os.O_NONBLOCK)
                except OSError: time.sleep(1)
            if fd is not None:
                os.set_blocking(fd, True); self.w = os.fdopen(fd, 'w')
                while time.time() - t0 < 300:
                    if 'trials: starting' in open(f'{self.run}/log.txt', errors='replace').read(): return
                    time.sleep(1)
            self.stop()                                        # (a boot that hung: seen about once in ten)
        raise SystemExit('search.py: the trial server did not start')
    def stop(self):
        try: self.w.close()
        except Exception: pass
        try: os.killpg(self.proc.pid, signal.SIGTERM)
        except Exception: pass
    def submit(self, names):
        for n in names:
            m = int(n.split('@')[0].split('~')[0], 16); self.w.write(f'{n} {bits(m, 0)} {bits(m, 19)}\n')
        self.w.flush()
    def poll(self):
        """-> the results written since the last call"""
        with open(self.out) as f:
            f.seek(self.offset); data = f.read()
        end = data.rfind('\n') + 1; out = []
        for ln in data[:end].splitlines():
            try: out.append(json.loads(ln))
            except ValueError: pass
        self.offset += end
        return out
    def evaluate(self, names, wait=90):
        """names: trial names (hex mask, optionally @k). -> {name: result or None}"""
        self.submit(names); got = {}; t0 = time.time(); want = set(names)
        while len(got) < len(want) and time.time() - t0 < wait:
            for r in self.poll():
                if r['name'] in want: got[r['name']] = r
            if len(got) < len(want): time.sleep(0.5)
        return {n: got.get(n) for n in names}
if __name__ == '__main__':
    tag = sys.argv[1]; jobs = int(sys.argv[2]) if len(sys.argv) > 2 else 9; hours = float(sys.argv[3]) if len(sys.argv) > 3 else 8
    rnd = random.Random(int(sys.argv[4]) if len(sys.argv) > 4 else 1)
    srv = Server(tag, jobs); seen = {}
    if os.path.exists(srv.out):
        for ln in open(srv.out):
            try: r = json.loads(ln)
            except ValueError: continue
            if '@' not in r['name']: seen[int(r['name'], 16)] = (-9, 0, [], False) if 'fail' in r else score(r)
    print(f'{len(seen)} trials read back', flush=True)
    srv.start(); t_end = time.time() + hours * 3600; t_log = 0; n0 = len(seen)
    def fresh():
        p = rnd.choice([0.06, 0.09, 0.12, 0.16, 0.2, 0.25]); return sum(1 << i for i in range(38) if rnd.random() < p)   # 2 to 10 blocks: more hit, and too many Bob-ombs die uselessly
    out = {}                                   # name -> time submitted; kept topped up so no core waits for the driver
    enum = None
    if len(sys.argv) > 5 and sys.argv[5].startswith('enum:'):
        import itertools
        enum = (sum(1 << b for b in c) for k in range(int(sys.argv[5][5:]) + 1) for c in itertools.combinations(range(38), k))
    retried = set()
    def propose():
        if enum is not None:
            for m in enum:
                if m not in seen and f'{m:010x}' not in out: return m
            return None
        pool = sorted(seen.items(), key=lambda kv: -kv[1][0])[:60]
        while True:
            u = rnd.random()
            if not pool or u < 0.6: m = fresh()
            else:
                a = pool[min(int(rnd.expovariate(1 / 12)), len(pool) - 1)][0]
                if u < 0.8: m = a ^ (1 << rnd.randrange(38))
                elif u < 0.9: m = a ^ (1 << rnd.randrange(38)) ^ (1 << rnd.randrange(38))
                else:
                    b = rnd.choice(pool)[0]; mask = rnd.getrandbits(38); m = (a & mask) | (b & ~mask)
            if m not in seen and f'{m:010x}' not in out: return m
    while time.time() < t_end:
        for r in srv.poll():
            if '@' in r['name'] or r['name'] not in out: continue
            del out[r['name']]; m = int(r['name'], 16)
            if 'fail' in r:
                if m not in retried: retried.add(m); out[r['name']] = time.time(); srv.submit([r['name']])   # (once more: a child that hung)
                else: seen[m] = (-9, 0, [], False)
                continue
            seen[m] = score(r)
            if seen[m][3]:
                sp, pp = blocks(m)
                open(f'{L}/batch/{tag}.wins.txt', 'a').write(f'{m:010x} springs {sp} pswitches {pp} deaths {r["die"]}\n')
                print(f'WIN candidate {m:010x} springs {sp} pswitches {pp}', flush=True)
        now = time.time()
        for n in [n for n, t in out.items() if now - t > 180]: del out[n]; seen[int(n, 16)] = (-9, 0, [], False)
        new = []
        while len(out) < jobs * 3:
            m = propose()
            if m is None: break
            out[f'{m:010x}'] = now; new.append(f'{m:010x}')
        if enum is not None and not out and not new: print('every choice tried', flush=True); break
        if new: srv.submit(new)
        if now - t_log > 600:
            t_log = now; top = sorted(seen.items(), key=lambda kv: -kv[1][0])[:5]
            print(f'{time.strftime("%H:%M")} trials {len(seen)} (+{len(seen) - n0}) best ' + ' '.join(f'{m:010x}:{v[0]}/{v[1]}' for m, v in top), flush=True)
        if srv.proc.poll() is not None: print('server exited; restarting', flush=True); out.clear(); srv.start()
        time.sleep(0.3)
    srv.stop()
