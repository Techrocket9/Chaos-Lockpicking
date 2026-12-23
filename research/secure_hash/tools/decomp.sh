#!/bin/sh
# Decompile functions with Ghidra from a private copy of the repo's "quick" projects, so that this never
# locks or changes extracted/ghidra_quick* (another session may be using them).
# Usage: research/secure_hash/tools/decomp.sh v3.0.3|v1.0.0 0xADDR [0xADDR...]   -> research/secure_hash/build/decomp-<ver>/<addr>.c
# Addresses are offsets into main.elfless.bin and must be function entries (or inside a function Ghidra already knows).
# Runs one JVM at low priority.
set -e
R=$(cd "$(dirname "$0")/../../.." && pwd); B=$R/research/secure_hash/build; V=$1; shift
case $V in v3.0.3) SRC=$R/extracted/ghidra_quick303;; v1.0.0) SRC=$R/extracted/ghidra_quick;; *) echo "version?"; exit 2;; esac
P=$B/ghidra-$V; O=$B/decomp-$V; mkdir -p "$O"
if [ ! -d "$P" ]; then cp -R "$SRC" "$P"; rm -f "$P"/*.lock "$P"/*.lock~; fi
nice -n 19 "$(sh "$R/re/ghidra_headless.sh")" "$P" q -process main.elfless.bin -noanalysis \
  -scriptPath "$R/re/ghidra" -postScript Decomp.java "$O" "$@" > "$P/decomp.log" 2>&1 || true
grep -E "no function|ERROR" "$P/decomp.log" | head -5
for a in "$@"; do ls "$O" | grep -i "$(printf '%08x' $a)" >/dev/null || echo "(no file named for $a: it was inside another function, see $O)"; done
