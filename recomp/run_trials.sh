#!/bin/sh
# Boot one hidden game instance and run many inputs from it (LOCK_TRIALS, recomp/patches/lockhook.c): each line of
# <trials file> is "name springs pswitches" and gets one JSON line in <out.jsonl>. No time limit (run_course.sh has one).
# Usage: recomp/run_trials.sh <run folder> <pad script> <trials file> <out.jsonl> [jobs]
# TITLE_MOD=<mod dir> (required). QOS (default utility; none for no clamp), NICE (default 19) and the LOCK_TRIAL_*
# options pass through. <trials file> may be a named pipe, for a driver that feeds trials as results come in.
# With LOCK_TRIAL_WARPS=1 a line is "name warps" instead (a list of places to put Mario, as LOCK_WARPS), and
# LOCK_TRIAL_CROSS adds crossing events to each result (lockhook.c). RECOMP_BUILD as in run_course.sh.
P=$(cd "$(dirname "$0")/.." && pwd); R=$P/reference/smm2recomp/recomp
[ -n "$TITLE_MOD" ] || { echo "run_trials.sh: set TITLE_MOD to a title-course mod folder" >&2; exit 2; }
case "$1" in /*) O=$1 ;; *) O=$P/$1 ;; esac; mkdir -p "$O"
cp "$2" "$O/input.pad"
CLAMP=; [ -x /usr/sbin/taskpolicy ] && [ "${QOS:-utility}" != none ] && CLAMP="/usr/sbin/taskpolicy -c ${QOS:-utility}"   # (macOS only)
cd "$R/private/smm2" && env OBJC_DISABLE_INITIALIZE_FORK_SAFETY=YES RECOMP_NO_DISPLAY_PACE=1 LARECOMP_HIDDEN=1 LARECOMP_NO_AUDIO=1 RECOMP_NO_UPDATE_CHECK=1 SMM2_SEED=${SMM2_SEED:-4} SMM2_SEED_ALL=1 \
  RECOMP_MOD_DIR="$TITLE_MOD" LOCK_HIDE_TITLE=1 RECOMP_PAD_SCRIPT="$O/input.pad" RECOMP_TRACE_OUT="$O/trace.bin" RECOMP_TRACE_LEN=0x240 RECOMP_TRACE_EXIT=1 \
  LOCK_TRIALS="$3" LOCK_TRIALS_OUT="$4" LOCK_TRIAL_JOBS=${5:-1} \
  $CLAMP nice -n ${NICE:-19} "$R/${RECOMP_BUILD:-build/smm2}/smm2recomp" extracted > "$O/log.txt" 2>&1
echo "exit $? -> $O"
