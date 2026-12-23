#!/usr/bin/env python3
"""What this computer is, what it can do for a level, and how long a search would take on it. Reads and measures only.

Usage: python3 -I tools/hardware.py [--quick] [--json] [--model <model.c>] [--tries <N>] [--rate <tries a second>]
  --model   measure with this lock model (tools/lock.h) instead of the example (N7Q-04Y-GSF's)
  --tries   the expected number of tries until a win (1 / the odds): prints how long that takes here
  --rate    a speed you know from somewhere else, to turn into days beside the measured ones
  --quick   do not measure speeds
Also runs on another computer that has Python: copy the repo there, or the package made by tools/pack_search.py.
"""
import argparse, json, os, platform, shutil, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compute
P = compute.P
def sh(*c):
    try: return subprocess.run(c, capture_output=True, text=True, timeout=20).stdout.strip()
    except Exception: return ''
def span(s):
    for n, u in ((86400 * 365, 'years'), (86400, 'days'), (3600, 'hours'), (60, 'minutes')):
        if s >= n: return f'{s / n:,.1f} {u}'
    return f'{s:,.0f} seconds'
def hidden_cards():
    """Cards the system lists although OpenCL does not see them (a missing driver or package)."""
    sysn = platform.system()
    if sysn == 'Windows': t = sh('powershell', '-NoProfile', '-Command', '(Get-CimInstance Win32_VideoController).Name')
    elif sysn == 'Linux': t = '\n'.join(l.split(': ', 1)[-1] for l in sh('lspci').splitlines() if any(k in l for k in ('VGA', '3D controller', 'Display controller')))
    else: t = ''
    return [l.strip() for l in t.splitlines() if l.strip() and 'Basic' not in l and 'Remote' not in l]
def main():
    q = argparse.ArgumentParser(usage=__doc__); q.add_argument('--quick', action='store_true'); q.add_argument('--json', action='store_true')
    q.add_argument('--model', default=f'{P}/levels/N7Q-04Y-GSF/portable/lock.c'); q.add_argument('--tries', type=float); q.add_argument('--rate', type=float); o = q.parse_args()
    sysn, mach = platform.system(), platform.machine(); wsl = 'microsoft' in platform.release().lower(); threads, fast = compute.cores(); cards = compute.gpus(); cc = compute.compiler()
    cpu = sh('sysctl', '-n', 'machdep.cpu.brand_string') if sysn == 'Darwin' else next((l.split(':', 1)[1].strip() for l in open('/proc/cpuinfo') if l.startswith('model name')), mach) if sysn == 'Linux' else platform.processor()
    game = ('yes, tested' if sysn == 'Darwin' and mach == 'arm64' else 'probably (Intel Mac: the game runner supports it, this repo has not tried)' if sysn == 'Darwin'
            else 'through WSL2, not tried' if sysn == 'Windows' else 'inside WSL2, not tried' if wsl else 'probably (the game runner supports Linux, this repo has not tried)')
    d = dict(system=f'{sysn} {platform.release()} {mach}' + (' (WSL)' if wsl else ''), processor=cpu, threads=threads, fast_cores=fast, memory_gb=round(compute.memory() / 2**30), disk_free_gb=round(shutil.disk_usage(P).free / 1e9),
             compiler=' '.join(cc) if cc else None, runs_the_game=game, cards=[{k: v for k, v in g.items() if k not in ('platform', 'device')} for g in cards], speeds={})
    notes = []
    seen = ' '.join(g['name'].lower() for g in cards); miss = [h for h in hidden_cards() if not any(w in seen for w in h.lower().split() if any(c.isdigit() for c in w))]
    if miss: notes.append(f"The system lists {', '.join(miss)}, but OpenCL does not see it. " + ('Install the newest driver from the maker of the card.' if sysn == 'Windows' else
        'Inside WSL that is normal: run the search with Windows\' own Python instead.' if wsl else 'Install the OpenCL package for it (NVIDIA: nvidia-opencl-icd; AMD: rocm-opencl or mesa-opencl-icd; Intel: intel-opencl-icd) and ocl-icd.'))
    if not cc: notes.append('No C compiler: the graphics card works without one, the processor does not. `python3 -m pip install ziglang` in the .venv is the easy way to get one.')
    for g in cards:
        if not g['exact_divide']: notes.append(f"{g['name']}: divisions and square roots are not exactly rounded there. `lock_search.py ... check` shows whether that matters for a model.")
    if not o.quick and os.path.exists(o.model):
        src = compute.model_source(o.model); compute.be_kind(); n = max(1, fast - 1)
        if cc:
            c = compute.Cpu(src); d['speeds']['processor, one core'] = compute.rate(lambda f, k: c.batch(f, k))[0]; d['speeds'][f'processor, {n} cores'] = compute.rate(lambda f, k: c.batch(f, k, threads=n), start=64 * n)[0]
        for g in cards:
            try: G = compute.Gpu(g, src); d['speeds'][g['name']] = compute.rate(lambda f, k: G.batch(f, min(k, G.fit())), start=1024)[0]
            except RuntimeError as e: notes.append(str(e)[:300])
    d['notes'] = notes
    if o.json: print(json.dumps(d, indent=1)); return
    print(f"system      {d['system']}\nprocessor   {cpu}: {threads} threads, {fast} fast cores\nmemory      {d['memory_gb']} GB; {d['disk_free_gb']} GB free on this disk\ncompiler    {d['compiler'] or 'none'}\nruns the game: {game}")
    for g in cards: print(f"graphics    {g['name']} ({g['vendor']}): {g['units']} units at {g['mhz'] or '?'} MHz, {g['memory'] / 2**30:.0f} GB" + (' shared with the system' if g['shared_memory'] else ''))
    if not cards: print('graphics    none that OpenCL can use')
    if d['speeds']:
        print(f'speed, in tries a second of {os.path.relpath(o.model, P)}:')
        for k, v in d['speeds'].items(): print(f'  {k:32} {v:12,.0f}' + (f'   {span(o.tries / v)} for {o.tries:,.0f} tries' if o.tries else ''))
        if o.tries: print('  (that is the average. One search in five takes more than 1.6 times as long, one in twenty 3 times.)')
    if o.rate and o.tries: print(f'  at {o.rate:,.0f} a second               {span(o.tries / o.rate)}')
    for n in notes: print('note:', n)
if __name__ == '__main__': main()
