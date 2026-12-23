#!/bin/sh
# trialsB.sh <name> <trials file> <auto|noauto> [jobs] [ticks]   as trials.sh, from a base run in which the coin blaster on
# top of column 227 is knocked off first: Mario is put at (227.5, 25) at 2,195, jumps at 2,210 (A from pad position
# 2,209) and is parked at 2,240; the game is forked at 2,262. "auto": the entry's own bonk into (218, 18) is in the
# base (parked from 2,041); "noauto": parked at 1,985, before it. Codes must have their first lift at 2,298 or later.
cd "$(dirname "$0")/../.."
R=extracted/levels/RRB-LMG-Q4G/runs/$1; mkdir -p $R
printf '30 -\n1916 RIGHT\n263 -\n8 A\n400 -\n' > $R/base.pad
PARK=3768.10009765625:224.0
case "$3" in auto) W="2041:$PARK,2195:3640.0:400.0,2240:$PARK" ;; noauto) W="1985:$PARK,2195:3640.0:400.0,2240:$PARK" ;; *) echo "auto or noauto" >&2; exit 2 ;; esac
start=$(date +%s)
TITLE_MOD=$PWD/extracted/levels/RRB-LMG-Q4G/title_mod RECOMP_BUILD=${BUILD:-build/smm2_rrb} LOCK_WARPS="$W" \
  LOCK_TRIAL_WARPS=1 LOCK_TRIAL_AT=2262 LOCK_TRIAL_TICKS=${5:-11138} LOCK_TRIAL_SECONDS=${SECONDS_MAX:-300} LOCK_TRIAL_TAKE_LOCKS=1 \
  LOCK_TRIAL_CROSS="${CROSS:-95:x:3720,47:y:<192,95:vy:3.2,244:y:<256}" \
  LOCK_TRIAL_SNAP=${SNAP-162:12300:50:52} \
  sh recomp/run_trials.sh $R $R/base.pad $PWD/$2 $PWD/$R/trials.jsonl ${4:-1}
echo "wall $(( $(date +%s) - start )) s"
