#!/usr/bin/env python3
"""Search a portable lock model (tools/lock.h) on whatever this computer has: any graphics card, the processor, or both.

  python3 -I tools/lock_search.py <model.c> check [tries]            all devices give the same scores (do this first)
        --save <file> keeps them; --expect <file> compares with those of another computer
  python3 -I tools/lock_search.py <model.c> bench                    tries a second of each device
  python3 -I tools/lock_search.py <model.c> odds [tries]             how often each score comes up
  python3 -I tools/lock_search.py <model.c> one <hex words> ...      the score of given inputs (words joined by commas)
  python3 -I tools/lock_search.py <model.c> run --out <file> [--first N] [--count N] [--part K/M]
        goes through the inputs in order. Run the same line again and it goes on where <file> ends. --part 2/3: this
        computer does the 2nd of 3 equal parts of the range (needs --count), so that several computers share a search.

Options: --use gpu|cpu|all (default: gpu if there is one, else cpu), --threads N (default: the fast cores but one),
--rest X (pause X times as long as each piece of card work: 1 = half speed, cool and quiet).
To stop a run: create the file <file>.stop, or end the program; at most one batch is lost.
Without a C compiler the graphics card works alone: then check with --expect.
Lines: WIN / NEAR index score input; PROGRESS; HIST score:count; NEXT the index to go on from.
"""
import argparse, collections, os, re, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compute
GAVE_UP = 0x80000000
def main():
    q = argparse.ArgumentParser(usage=__doc__); q.add_argument('model'); q.add_argument('what', choices=['check', 'bench', 'odds', 'one', 'run']); q.add_argument('rest_', nargs='*')
    q.add_argument('--use', choices=['gpu', 'cpu', 'all']); q.add_argument('--threads', type=int, default=max(1, compute.cores()[1] - 1)); q.add_argument('--rest', type=float, default=0.0)
    q.add_argument('--out'); q.add_argument('--first', type=int, default=0); q.add_argument('--count', type=int); q.add_argument('--part'); q.add_argument('--batch', type=int); q.add_argument('--save'); q.add_argument('--expect'); o = q.parse_args()
    src = compute.model_source(o.model); cpu = None
    try: cpu = compute.Cpu(src)
    except RuntimeError as e: print(f'processor: {e}')
    cards = []
    for g in compute.gpus():
        try: cards.append(compute.Gpu(g, src))
        except RuntimeError as e: print(f"{g['name']}: {e}")
    if not cpu and not cards: sys.exit('Nothing here can run the model: no C compiler (install one, or `pip install ziglang`) and no graphics card with OpenCL.')
    ref_dev = cpu or cards[0]; compute.be_kind(); use = o.use or ('gpu' if cards else 'cpu')
    if use != 'gpu' and not cpu: sys.exit('The processor needs a C compiler: install one, or `pip install ziglang`.')
    if o.what == 'check':
        bad = 0; runs = []
        if o.expect: ref = [int(x) for x in open(o.expect).read().split()]; n = len(ref); print(f'compared with {n} scores from another computer')
        else: n = int(o.rest_[0]) if o.rest_ else 2048; ref = cpu.batch(0, n, threads=o.threads) if cpu else sys.exit('check needs a C compiler, or --expect <file> with the scores from a computer that has one')
        if o.save: open(o.save, 'w').write(' '.join(map(str, ref)) + '\n')
        if cpu: runs = [('processor', cpu.batch(0, n, threads=o.threads)), ('processor, in short pieces', cpu.batch(0, n, threads=o.threads, chunk=97)), ('processor, given inputs', cpu.batch(0, n, inputs=[cpu.input(i) for i in range(n)], threads=o.threads))]
        try:
            if not cpu: raise RuntimeError
            runs.append(('processor, build with cleared variables', compute.Cpu(src, ['-ftrivial-auto-var-init=zero']).batch(0, n, threads=o.threads)))
        except RuntimeError: pass
        runs += [(g.name, g.batch(0, n)) for g in cards]
        for name, r in runs: d = sum(a != b for a, b in zip(ref, r)); bad += d > 0; print(f"{'OK ' if not d else 'BAD'} {name}: {n - d} of {n} the same")
        if not cards: print('no graphics card found: the processor alone')
        for g in cards:
            if not g.info['exact_divide']: print(f'NOTE {g.name}: its divisions and square roots are not exactly rounded; a model that uses them may differ')
        print('scores seen:', dict(sorted(collections.Counter(ref).items()))); sys.exit(bad > 0)
    if o.what == 'one':
        ins = [[int(w, 16) for w in a.split(',')] for a in o.rest_]
        for a, s in zip(o.rest_, ref_dev.batch(0, len(ins), inputs=ins)): print(a, 'score', s & ~GAVE_UP, 'GAVE UP' if s & GAVE_UP else '')
        return
    if o.what == 'bench':
        if cpu: r1, _ = compute.rate(lambda f, n: cpu.batch(f, n)); rn, _ = compute.rate(lambda f, n: cpu.batch(f, n, threads=o.threads), start=64 * o.threads); print(f'processor: {r1:,.0f} tries a second on one core, {rn:,.0f} on {o.threads}')
        for g in cards:
            r, n = compute.rate(lambda f, n: g.batch(f, min(n, g.fit())), start=1024); print(f'{g.name}: {r:,.0f} tries a second')
        return
    lo, count = o.first, o.count
    if o.what == 'odds': count = int(o.rest_[0]) if o.rest_ else 100000
    if o.part:
        k, m = map(int, o.part.split('/'))
        if not count or not 1 <= k <= m: sys.exit('--part K/M needs --count, and K from 1 to M')
        lo, hi = lo + count * (k - 1) // m, lo + count * k // m
    else: hi = lo + count if count else 1 << 62
    pos = lo; hist = collections.Counter(); f = None
    if o.what == 'run':
        if not o.out: sys.exit('run needs --out <file>')
        if os.path.exists(o.out):
            old = open(o.out).read(); nx = [int(x) for x in re.findall(r'^NEXT (\d+)$', old, re.M)]; rg = re.search(r'^RANGE (\d+) (\d+)$', old, re.M)
            if rg and (int(rg[1]), int(rg[2])) != (lo, hi): sys.exit(f'{o.out} belongs to another range ({rg[1]} to {rg[2]}): use another file')
            pos = nx[-1] if nx else lo
            for h in re.findall(r'^HIST (.*)$', old, re.M)[-1:]: hist.update({int(a): int(b) for a, b in (x.split(':') for x in h.split())})
        f = open(o.out, 'a', buffering=1)
        if pos == lo and not hist: f.write(f'MODEL {o.model}\nRANGE {lo} {hi}\n')
    def say(s, file=True, screen=True):
        if f and file: f.write(s + '\n')
        if screen: print(s, flush=True)
    dev = [(g.name, lambda a, n, g=g: g.batch(a, n, rest=o.rest), min(g.fit(), 1 << 20)) for g in cards] if use != 'cpu' else []
    if use != 'gpu' or not dev: dev.append(('processor', lambda a, n: cpu.batch(a, n, threads=o.threads), 256 * o.threads))
    size = {d[0]: min(o.batch or 1024, d[2]) for d in dev}; t0 = time.time(); done = 0; last = 0.0
    from concurrent.futures import ThreadPoolExecutor
    with ThreadPoolExecutor(len(dev)) as ex:
        while pos < hi and not (o.out and os.path.exists(o.out + '.stop')):
            jobs = []; a = pos
            for name, fn, cap in dev:
                n = min(size[name], hi - a)
                if n <= 0: break
                def work(fn=fn, a=a, n=n): t = time.time(); r = fn(a, n); return r, time.time() - t
                jobs.append((name, cap, a, n, ex.submit(work))); a += n
            for name, cap, b, n, j in jobs:
                r, d = j.result(); hist.update(r); done += n
                if not o.batch: size[name] = max(64, min(cap, int(n * min(4.0, 15.0 / max(d, 1e-3)))))     # batches of about 15 s
                for i, s in enumerate(r):
                    if s & GAVE_UP: continue
                    if s >= ref_dev.near: say(f"{'WIN' if s >= ref_dev.win else 'NEAR'} {b + i} {s} {','.join(f'{w:08x}' for w in ref_dev.input(b + i))}", screen=s >= ref_dev.win)
            pos = a
            if f: f.write('HIST ' + ' '.join(f'{k}:{v}' for k, v in sorted(hist.items())) + f'\nNEXT {pos}\n')
            if time.time() - last > 10 or pos >= hi: last = time.time(); say(f"PROGRESS {time.strftime('%Y-%m-%d %H:%M:%S')} {pos - lo:,} of {hi - lo if hi < 1 << 62 else 'open end'}, {done / (time.time() - t0):,.0f} a second")
    total = sum(hist.values()); gave = sum(v for k, v in hist.items() if k & GAVE_UP)
    print(f'{total:,} tries, {gave:,} given up'); [print(f'  score {k:3}: {v:12,}   one in {total / v:,.0f}') for k, v in sorted(hist.items()) if not k & GAVE_UP]
if __name__ == '__main__': main()
