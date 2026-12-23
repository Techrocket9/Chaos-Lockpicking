#!/bin/sh
# Record one visible, normal-speed run of the lock course to a 1080p, 60 frames per second H.264 .mp4 with the game's audio.
# Usage: record_run.sh <pad file> <out.mp4>
#   e.g. TITLE_MOD=$PWD/extracted/title_mod sh recomp/record_run.sh levels/N7Q-04Y-GSF/solutions/lock_tas.pad extracted/video/lock.mp4
# One game instance at a time; this one runs at normal priority so it holds 60 frames per second. The game window
# (1920x1080 pixels) comes to the front for the length of the run: leave it uncovered until it closes.
# Options (environment) and what is measured: see recomp/record_tools/record_run.py. Needs the Screen & System Audio Recording
# permission for the app it is started from; it checks, and stops with instructions if the permission is missing.
exec python3 -I "$(cd "$(dirname "$0")" && pwd)/record_tools/record_run.py" "$@"
