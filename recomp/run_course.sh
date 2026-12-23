#!/bin/sh
# Run one title-course mod hidden, with a pad script, and trace it (one low-priority game instance).
# Usage: recomp/run_course.sh <run> <pad script> [shot updates, comma separated]
#   <run>: a bare name writes to extracted/runs/<name> (N7Q-04Y-GSF's runs, by history); anything with a slash is a
#   folder relative to the repo root, e.g. extracted/levels/3V8-C74-BMF/runs/shaft2.
# TITLE_MOD=<mod dir> (required): the course to play, made by tools/make_title_mod.py.
# LOCK_HIDE_TITLE=1 in the environment: the title logo, "Press L + R", copyright and version are not drawn
# (recomp/patches/titlehide.c). Other options: SMM2_SEED, TRACE_LEN, SETTLE, QOS, and the LOCK_* hooks of
# recomp/patches/lockhook.c.
# RECOMP_BUILD=<folder under the clone's recomp/, default build/smm2>: another build of the game (a copy of
# build/smm2 rebuilt with `make GAME=smm2 B=<folder> all`), so hooks can be tried without replacing the binary that
# other work starts.
# RECOMP_NO_UPDATE_CHECK=1: the recomp does not ask GitHub for its newest release at each start, and its "Version ... is out"
# notice (drawn over the game from 25 s after the start, for 12 s) cannot end up in a screenshot.
P=$(cd "$(dirname "$0")/.." && pwd); R=$P/reference/smm2recomp/recomp
[ -n "$TITLE_MOD" ] || { echo "run_course.sh: set TITLE_MOD to a title-course mod folder (tools/make_title_mod.py)" >&2; exit 2; }
case "$1" in /*) O=$1 ;; */*) O=$P/$1 ;; *) O=$P/extracted/runs/$1 ;; esac; mkdir -p "$O"
cp "$2" "$O/input.pad"
CLAMP=; [ -x /usr/sbin/taskpolicy ] && [ "${QOS:-utility}" != none ] && CLAMP="/usr/sbin/taskpolicy -c ${QOS:-utility}"   # (macOS only)
cd "$R/private/smm2" && env RECOMP_NO_DISPLAY_PACE=1 LARECOMP_HIDDEN=1 LARECOMP_NO_AUDIO=1 RECOMP_NO_UPDATE_CHECK=1 SMM2_SEED=${SMM2_SEED:-4} SMM2_SEED_ALL=1 \
  RECOMP_MOD_DIR="$TITLE_MOD" LOCK_RNG_OUT="$O/rng.bin" LOCK_ACT_OUT="$O/act.bin" RECOMP_PAD_SCRIPT="$O/input.pad" RECOMP_TRACE_OUT="$O/trace.bin" \
  RECOMP_TRACE_EXIT=1 RECOMP_TRACE_LEN=${TRACE_LEN:-0x3000} ${3:+RECOMP_TRACE_SHOT="$3"} RECOMP_TRACE_SHOT_DIR="$O" RECOMP_TRACE_SHOT_SETTLE=${SETTLE:-300} \
  perl -e 'alarm 1800; exec @ARGV' $CLAMP nice -n 19 "$R/${RECOMP_BUILD:-build/smm2}/smm2recomp" extracted > "$O/log.txt" 2>&1
echo "exit $? -> $O"
