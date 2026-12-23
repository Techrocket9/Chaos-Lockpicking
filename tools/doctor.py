#!/usr/bin/env python3
"""What this computer has and lacks for working on a level. Reads only; changes nothing.

Usage (repo root): python3 -I tools/doctor.py [--json]
Exit status 0 when a course can be run in the game, 1 when something is missing for that.
Each line: OK / MISSING / NOTE, what it is, and for a missing one what supplies it (mostly tools/setup_lab.sh).
How fast this computer can search, and what would help, is another question: python3 -I tools/hardware.py
"""
import glob, json, os, platform, re, shutil, subprocess, sys
P = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); R = f'{P}/reference/smm2recomp/recomp'
COMMIT = 'ec42cef0f929f4840bdc0dc07b74bd6d3ee3e405'
rows = []
def row(name, ok, detail='', fix='', need=True): rows.append(dict(name=name, state='OK' if ok else 'MISSING' if need else 'NOTE', detail=detail, fix='' if ok else fix))
def out(*cmd):
    try: return subprocess.run(cmd, capture_output=True, text=True, timeout=20).stdout.strip()
    except Exception: return ''
system, chip = platform.system(), platform.machine(); mac = system == 'Darwin'
if mac and chip == 'arm64': row('computer that can run the game', True, 'Apple-silicon Mac: tested')
elif mac or system == 'Linux':
    row('computer that can run the game', False, f'{system} {chip}', 'should work but has never been tried with this repo. Compare one known input with its '
        'recorded result before trusting a run (lab-setup skill, "Check that it works")', need=False)
else: row('computer that can run the game', False, f'{system} {chip}', 'on Windows, work inside WSL2 (Ubuntu), where this counts as Linux; searching works on Windows as it is')
LIB = 'smm2game.dylib' if mac else 'smm2game.so'
gb = shutil.disk_usage(P).free / 1e9
built = all(os.path.exists(f'{R}/build/smm2/{f}') for f in ('smm2recomp', LIB))   # (the library is linked last)
# measured 2026-12-21: clone, build and tools take 2 GB; unpacking the game in smm2recomp's own setup up to 9 GB more; run logs grow with use
row('free disk space', gb > 15, f'{gb:.0f} GB free', 'free some space: 15 GB is enough for the setup and the first runs', need=not built)
if mac:
    row('Xcode command line tools', bool(out('xcode-select', '-p')) and bool(shutil.which('make')), '', 'xcode-select --install')
    brew = out('brew', '--prefix') if shutil.which('brew') else ''
    row('Homebrew sdl3, ffmpeg', bool(brew) and all(os.path.isdir(f'{brew}/opt/{f}') for f in ('sdl3', 'ffmpeg')), '', 'install Homebrew (brew.sh), then: brew install sdl3 ffmpeg')
else:
    lacking = [t for t in ('clang', 'ld.lld', 'make', 'git', 'ffmpeg', 'perl') if not shutil.which(t)] + [p for p in ('sdl3', 'vulkan', 'shaderc') if subprocess.run(
        ['sh', '-c', f'pkg-config --exists {p}'], capture_output=True).returncode]
    row('compiler and libraries', not lacking, 'not found: ' + ', '.join(lacking) if lacking else '',
        'Debian / Ubuntu: sudo apt install clang lld make git perl pkg-config python3-venv ffmpeg libsdl3-dev libvulkan-dev libshaderc-dev libvulkan-memory-allocator-dev mesa-vulkan-drivers')
row('Python packages', '1' in out(f'{P}/.venv/bin/python', '-c', 'import numpy, capstone, cryptography; print(1)'), '.venv', 'bash tools/setup_lab.sh python')
head = out('git', '-C', f'{P}/reference/smm2recomp', 'rev-parse', 'HEAD') if os.path.isdir(f'{P}/reference/smm2recomp/.git') else ''
row('game runner source (smm2recomp)', head == COMMIT, head[:7] or 'not cloned', 'bash tools/setup_lab.sh recomp')
D = f'{R}/private/smm2'
row("the player's own game files, 3.0.3", os.path.exists(f'{D}/extracted/exefs/main') and os.path.isdir(f'{D}/extracted/romfs/Course'), '',
    "set up by the player in smm2recomp's own setup screen, from their own copy of the game; then: bash tools/setup_lab.sh game")
row('system fonts', bool(glob.glob(f'{D}/fonts/*.bfttf')), '', 'part of the game step above')
try: hooked = open(f'{P}/recomp/patches/lockhook.c').read() == open(f'{R}/games/smm2/lockhook.c').read()
except OSError: hooked = False
row('measuring hooks installed', hooked, '', 'bash tools/setup_lab.sh build')
row('game built', built, '', 'bash tools/setup_lab.sh build')
if built and hooked:   # an older program next to newer hooks: options the notes name would be ignored without a word
    want = set(re.findall(r'ENV\("(LOCK_\w+)"\)', open(f'{P}/recomp/patches/lockhook.c').read()))
    def lacks(b): d = b''.join(open(f'{b}/{f}', 'rb').read() for f in ('smm2recomp', LIB) if os.path.exists(f'{b}/{f}')); return sorted(w for w in want if w.encode() + b'\0' not in d)
    old = lacks(f'{R}/build/smm2')
    full = [f'build/{os.path.basename(b)}' for b in sorted(glob.glob(f'{R}/build/smm2_*')) if os.path.exists(f'{b}/{LIB}') and not lacks(b)] if old else []
    row('game built with all current hooks', not old, f'without {len(old)} options, e.g. {", ".join(old[:4])}' if old else '',
        (f'put RECOMP_BUILD={full[-1]} before run_course.sh and run_trials.sh, or: ' if full else '') + 'bash tools/setup_lab.sh build', need=False)
gh = out('sh', f'{P}/re/ghidra_headless.sh')
row('code reading (Ghidra project, 3.0.3 image)', bool(gh) and os.path.exists(f'{P}/extracted/v3.0.3/xrefs.npz') and os.path.isdir(f'{P}/extracted/ghidra_quick303/q.rep'), '',
    'needed from the simulator stage on: Ghidra (ghidra-sre.org, or on a Mac: brew install ghidra), then: bash tools/setup_lab.sh image', need=False)
missing = [r for r in rows if r['state'] == 'MISSING']
if '--json' in sys.argv: print(json.dumps(dict(ready=not missing, checks=rows), indent=1))
else:
    for r in rows: print(f"{r['state']:8}{r['name']}" + (f"  ({r['detail']})" if r['detail'] else '') + (f"\n        -> {r['fix']}" if r['fix'] else ''))
    print('\nReady to run a course in the game.' if not missing else f'\nNot ready: {len(missing)} missing. Do them in this order; the first is: {missing[0]["name"]}.'
               + (' The game files take longest to get: ask the player about them before anything else.' if any('game files' in r['name'] for r in missing) else ''))
    print('How fast this computer can search, and what would help: python3 -I tools/hardware.py')
sys.exit(1 if missing else 0)
