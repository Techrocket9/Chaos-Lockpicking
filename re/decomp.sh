#!/bin/sh
# Decompile functions at the given image addresses with the no-analysis Ghidra project.
# Usage: re/decomp.sh 0xADDR [0xADDR...]   -> extracted/decomp/<addr>.c
cd "$(dirname "$0")/.." && G=$(sh re/ghidra_headless.sh) || exit 1
"$G" extracted/ghidra_quick q -process main.elfless.bin -noanalysis -scriptPath re/ghidra -postScript Decomp.java extracted/decomp "$@" > extracted/ghidra_quick/decomp.log 2>&1
grep -E "no function|ERROR" extracted/ghidra_quick/decomp.log | head
