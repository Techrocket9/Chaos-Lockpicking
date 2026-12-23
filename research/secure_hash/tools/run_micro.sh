#!/bin/sh
# Run one micro-course in smm2recomp, hidden, one instance, low priority. NOT RUN YET (stage 0 made no game runs).
# Usage: research/secure_hash/tools/run_micro.sh <name>      (after: microcourse.py <name>)
# Everything it writes goes under research/secure_hash/build/: its own title-screen mod folder (the shared
# extracted/title_mod is not touched) and build/runs/<name>/ (trace, log, screenshots, and sim.bin if the simhook
# draft has been installed and the recomp rebuilt). Check that no other recomp instance is running first.
set -e
P=$(cd "$(dirname "$0")/../../.." && pwd); B=$P/research/secure_hash/build; R=$P/reference/smm2recomp/recomp
N=$1; M=$B/micro/$N; O=$B/runs/$N; T=$B/title_mod_$N
[ -f "$M.bcd" ] || { echo "build it first: python3 -I research/secure_hash/tools/microcourse.py $N"; exit 1; }
pgrep -x smm2recomp >/dev/null && { echo "another smm2recomp is running; not starting a second one"; exit 1; }
mkdir -p "$O"; cp "$M.pad" "$O/input.pad"
python3 -I "$P/tools/make_title_mod.py" "$R/private/smm2/extracted/romfs" "$M.bcd" "$T" >/dev/null
SHOTS=$(cat "$M.shots" 2>/dev/null || true)
cd "$R/private/smm2" && env RECOMP_NO_DISPLAY_PACE=1 LARECOMP_HIDDEN=1 LARECOMP_NO_AUDIO=1 SMM2_SEED=4 SMM2_SEED_ALL=1 \
  RECOMP_MOD_DIR="$T" RECOMP_PAD_SCRIPT="$O/input.pad" RECOMP_TRACE_OUT="$O/trace.bin" RECOMP_TRACE_EXIT=1 \
  RECOMP_TRACE_LEN=0x400 LOCK_RNG_OUT="$O/rng.bin" SIM_OUT="$O/sim.bin" \
  ${SHOTS:+RECOMP_TRACE_SHOT="$SHOTS"} RECOMP_TRACE_SHOT_DIR="$O" RECOMP_TRACE_SHOT_SETTLE=${SETTLE:-300} \
  perl -e 'alarm 900; exec @ARGV' $([ -x /usr/sbin/taskpolicy ] && echo /usr/sbin/taskpolicy -c utility) nice -n 19 "$R/build/smm2/smm2recomp" extracted > "$O/log.txt" 2>&1
echo "exit $? -> $O"
