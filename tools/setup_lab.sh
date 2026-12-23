#!/bin/bash
# Build everything the repo needs that git does not carry, one step at a time. Each step can be run again safely.
# Usage (repo root): bash tools/setup_lab.sh <step> ...      What is still missing: python3 -I tools/doctor.py
#
#   python                     .venv (numpy, capstone, cryptography) for the repo's own scripts
#   recomp                     clone smm2recomp at the commit the hooks were written for, and its Python
#   game [--from <folder>]     use the game files that smm2recomp's own setup screen has laid out from the player's copy of
#                              the game. The folder is smm2recomp's data folder: found by itself in its usual place.
#   build                      install the hooks (recomp/patches/apply.sh), translate the game to C and compile it
#   image                      the flat 3.0.3 program image, its cross references and a Ghidra project (for reading code)
#
# Tested on an Apple-silicon Mac only. An Intel Mac and Linux should work and have not been tried; Windows needs WSL2.
# JOBS=<n> (default 4) limits the compile; everything heavy runs at low priority.
# SMM2RECOMP_URL overrides where the clone comes from (e.g. another copy on this machine).
set -euo pipefail
cd "$(dirname "$0")/.."; P=$PWD; R=reference/smm2recomp/recomp; COMMIT=ec42cef0f929f4840bdc0dc07b74bd6d3ee3e405
MAIN_SHA=8d838d99      # exefs/main of 3.0.3 starts with this SHA-256; the hooks' addresses fit no other version
LOW="nice -n 19"; [ -x /usr/sbin/taskpolicy ] && LOW="/usr/sbin/taskpolicy -c utility $LOW"
LIB=smm2game.so; [ "$(uname -s)" = Darwin ] && LIB=smm2game.dylib
LOGS=extracted/setup_logs; mkdir -p "$LOGS"
die() { echo "setup_lab: $*" >&2; exit 1; }
sha() { python3 -I -c 'import hashlib, sys; print(hashlib.sha256(open(sys.argv[1], "rb").read()).hexdigest())' "$1"; }
step=${1:-}; [ $# -gt 0 ] && shift
case "$step" in
python)
    [ -x .venv/bin/python ] || python3 -m venv .venv
    .venv/bin/python -m pip install -q numpy capstone cryptography
    .venv/bin/python -c 'import numpy, capstone, cryptography; print("python: ok")' ;;
recomp)
    if [ ! -d reference/smm2recomp/.git ]; then
        mkdir -p reference; git clone -q "${SMM2RECOMP_URL:-https://github.com/smm2recomp/smm2recomp}" reference/smm2recomp
        git -C reference/smm2recomp checkout -q "$COMMIT"
    fi
    [ "$(git -C reference/smm2recomp rev-parse HEAD)" = "$COMMIT" ] || die "reference/smm2recomp is not at $COMMIT: the hooks are written for that commit"
    make -C "$R" venv > "$LOGS/recomp_venv.log" 2>&1 || die "the recomp's Python failed: $LOGS/recomp_venv.log"
    echo "recomp: ok" ;;
game)
    from=
    while [ $# -gt 0 ]; do case "$1" in --from) from=${2:?--from needs a folder}; shift 2 ;; *) die "unknown option $1" ;; esac; done
    D=$P/$R/private/smm2; [ -d "$R" ] || die "run the recomp step first"
    if [ -z "$from" ]; then
        for d in "$HOME/Library/Application Support/org.smcraft.smm2recomp" "${XDG_DATA_HOME:-$HOME/.local/share}/smm2recomp" "$D"; do
            [ -f "$d/extracted/exefs/main" ] && { from=$d; break; }
        done
        [ -n "$from" ] || die "no set-up game files found. Install smm2recomp, let its own setup screen take the player's game files, start the game once, then run this again (--from <its data folder> if it is in an unusual place)"
    fi
    from=$(cd "$from" 2>/dev/null && pwd -P) || die "no such folder"
    for f in extracted/exefs/main extracted/romfs/Course fonts sysdata; do [ -e "$from/$f" ] || die "$from has no $f: it is not a finished smm2recomp data folder"; done
    ls "$from"/fonts/*.bfttf > /dev/null 2>&1 || die "$from/fonts is empty: smm2recomp's setup did not finish with the firmware"
    case "$(sha "$from/extracted/exefs/main")" in $MAIN_SHA*) ;; *) die "these files are not version 3.0.3 of the game, the only one the hooks fit" ;; esac
    mkdir -p "$D"
    if [ "$from" != "$(cd "$D" && pwd -P)" ]; then
        for f in extracted fonts sysdata; do
            [ -L "$D/$f" ] && rm "$D/$f"
            [ -e "$D/$f" ] && die "$R/private/smm2/$f is there already and is not a link: look at it, and move it away if it is not needed"
            ln -s "$from/$f" "$D/$f"      # (only read from here; nothing is copied)
        done
    fi
    echo "game: ok (from $from)" ;;
build)
    [ -f "$R/private/smm2/extracted/exefs/main" ] || die "run the game step first"
    sh recomp/patches/apply.sh || die "the hooks did not install"
    echo "build: 15 to 40 minutes the first time; log in $LOGS/build.log"
    $LOW make -C "$R" GAME=smm2 gen > "$LOGS/build.log" 2>&1 && $LOW make -C "$R" GAME=smm2 -j"${JOBS:-4}" all >> "$LOGS/build.log" 2>&1 || die "the build failed: $LOGS/build.log"
    [ -x "$R/build/smm2/smm2recomp" ] && [ -f "$R/build/smm2/$LIB" ] || die "no program came out: $LOGS/build.log"
    echo "build: ok" ;;
image)
    M=$R/private/smm2/extracted/exefs/main; O=extracted/v3.0.3; [ -f "$M" ] || die "run the game step first"
    mkdir -p "$O" extracted/decomp303
    read -r text ro data bss < <(python3 -I re/nso.py "$M" "$O/main.elfless.bin") || die "the program file did not unpack"
    .venv/bin/python -I re/relocate.py "$O/main.elfless.bin"
    .venv/bin/python -I re/build_xrefs.py "$O/main.elfless.bin" "$text" "$O/xrefs.npz"
    if [ ! -d extracted/ghidra_quick303/q.rep ]; then
        G=$(sh re/ghidra_headless.sh) || die "Ghidra is missing (ghidra-sre.org, or on a Mac: brew install ghidra); needed only to read the game's code"
        mkdir -p extracted/ghidra_quick303
        $LOW "$G" extracted/ghidra_quick303 q -import "$O/main.elfless.bin" -loader BinaryLoader -processor AARCH64:LE:64:v8A \
            -scriptPath re/ghidra -preScript SplitBlocks.java "$ro" "$data" "$bss" -noanalysis > extracted/ghidra_quick303/import.log 2>&1
        [ -d extracted/ghidra_quick303/q.rep ] || die "Ghidra import failed: extracted/ghidra_quick303/import.log"
    fi
    echo "image: ok" ;;
*) sed -n '2,14p' "$0"; exit 2 ;;
esac
