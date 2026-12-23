#!/usr/bin/env python3
"""Make a zip that runs a search on another computer: Windows, Linux or Mac, with any graphics card, nothing to compile.

Usage: python3 -I tools/pack_search.py <model.c> <out.zip> --count <N> [--first <N>] [--part K/M]
The person unpacks it and double-clicks start.cmd (Windows) or runs `sh start.sh` (others). It needs Python 3, which
the script asks for if it is missing. It first checks that the card gives the same scores as this computer, then
searches; results.txt is what comes back. Starting again goes on where it stopped. stop.cmd / stop.sh stops it.
Several computers: one zip each, with --part 1/3, 2/3, 3/3.
"""
import argparse, os, sys, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compute
q = argparse.ArgumentParser(usage=__doc__); q.add_argument('model'); q.add_argument('zip'); q.add_argument('--count', type=int, required=True); q.add_argument('--first', type=int, default=0); q.add_argument('--part'); o = q.parse_args()
src = compute.model_source(o.model); cpu = compute.Cpu(src); expect = ' '.join(map(str, cpu.batch(0, 2048, threads=4))) + '\n'
arg = f'run --out results.txt --first {o.first} --count {o.count}' + (f' --part {o.part}' if o.part else '')
README = f'''This folder searches for the input that opens a Super Mario Maker 2 course. It holds no game files.

Windows: double-click start.cmd. Others: open a terminal here and type  sh start.sh
It needs Python 3 (python.org, or the Microsoft Store). Keep the computer from going to sleep while it runs.
You can go on using the computer. If it gets loud or slow, add  --rest 1  to the end of the last line of the start file.
To stop: stop.cmd (or  sh stop.sh), or just close the window. Starting again goes on where it stopped.
Send back results.txt. A line that begins with WIN is what we are looking for.
'''
win = f'''@echo off
cd /d "%~dp0"
del results.txt.stop 2>nul
set PY=
py -3 --version >nul 2>nul && set PY=py -3
if not defined PY python --version >nul 2>nul && set PY=python
if not defined PY echo Python 3 is missing. Get it from python.org or the Microsoft Store, then start this again. & pause & exit /b 1
%PY% -I tools\\lock_search.py model.c check --expect expect.txt || (echo This computer does not give exact results: do not use it for this search. & pause & exit /b 1)
%PY% -I tools\\lock_search.py model.c {arg}
pause
'''
nix = f'''#!/bin/sh
cd "$(dirname "$0")" && rm -f results.txt.stop
command -v python3 >/dev/null || {{ echo "Python 3 is missing: install it, then start this again."; exit 1; }}
python3 -I tools/lock_search.py model.c check --expect expect.txt || {{ echo "This computer does not give exact results: do not use it for this search."; exit 1; }}
python3 -I tools/lock_search.py model.c {arg}
'''
T = os.path.dirname(os.path.abspath(__file__))
with zipfile.ZipFile(o.zip, 'w', zipfile.ZIP_DEFLATED) as z:
    d = os.path.splitext(os.path.basename(o.zip))[0]
    for n, t in (('README.txt', README.replace('\n', '\r\n')), ('start.cmd', win.replace('\n', '\r\n')), ('start.sh', nix), ('stop.cmd', '@echo stop> "%~dp0results.txt.stop"\r\n'),
                 ('stop.sh', '#!/bin/sh\ntouch "$(dirname "$0")/results.txt.stop"\n'), ('model.c', src), ('expect.txt', expect)): z.writestr(f'{d}/{n}', t)
    for f in ('lock_search.py', 'compute.py'): z.write(f'{T}/{f}', f'{d}/tools/{f}')
print(f'{o.zip}: {os.path.getsize(o.zip) / 1e3:.0f} KB, inputs {o.first:,} to {o.first + o.count:,}' + (f', part {o.part}' if o.part else ''))
