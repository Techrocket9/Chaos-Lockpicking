#!/bin/sh
# Same as decomp.sh for the v3.0.3 image. Usage: re/decomp303.sh 0xADDR [0xADDR...]   -> extracted/decomp303/<addr>.c
# Ghidra locks its project, so two of these cannot share one. For work running side by side, set GHIDRA_PROJ to a
# folder of your own (e.g. extracted/ghidra_quick303_a): it is copied from extracted/ghidra_quick303 (46 MB) on first use.
cd "$(dirname "$0")/.." && G=$(sh re/ghidra_headless.sh) || exit 1
PROJ=${GHIDRA_PROJ:-extracted/ghidra_quick303}
[ -d "$PROJ" ] || cp -R extracted/ghidra_quick303 "$PROJ"
LOW="nice -n 19"; [ -x /usr/sbin/taskpolicy ] && LOW="/usr/sbin/taskpolicy -b $LOW"
$LOW "$G" "$PROJ" q -process main.elfless.bin -noanalysis -scriptPath re/ghidra -postScript Decomp.java extracted/decomp303 "$@" > "$PROJ"/decomp.log 2>&1
grep -E "no function|ERROR" "$PROJ"/decomp.log | head
