#!/bin/sh
# trials.sh <name> <trials file> [jobs] [ticks]   codes as warp lists (warp_code.py trials), all from one boot:
# the game is forked at update 1,980 (Mario at rest in row 17, no button down) and each code runs to 1,980 + ticks
# (default to 13,400) with nothing drawn. Events kept per code: a Goomba reaching x 232.5, the icicle leaving y 12,
# a Goomba's defeated hop, a star falling below y 16 (into the pen); and where the Dry Bones is every 50 updates from 12,300 ("snap"). Results: runs/<name>/trials.jsonl (warp_code.py score).
# Environment: SNAP (the snapshot rule, empty for none), CROSS (other crossing rules; keep the first four), BUILD (the
# build folder in the clone), MOD (the title mod under extracted/levels/RRB-LMG-Q4G, default title_mod; title_mod_v1 is
# the deleted first upload, v1_code.py); LOCK_TRIAL_* variables of the hook pass through (LOCK_TRIAL_TREE, ..._STOP_MISS). A full-length trial (all 60 drops) is 28100 ticks with SNAP=162:12300:50:356 and
# BUILD=build/smm2_rrb2 (the hook with room for that many events; from the blaster-off base, trialsB.sh, 27818 ticks).
cd "$(dirname "$0")/../.."
R=extracted/levels/RRB-LMG-Q4G/runs/$1; mkdir -p $R
printf '30 -\n1916 RIGHT\n400 -\n' > $R/base.pad
start=$(date +%s)
TITLE_MOD=$PWD/extracted/levels/RRB-LMG-Q4G/${MOD:-title_mod} RECOMP_BUILD=${BUILD:-build/smm2_rrb} \
  LOCK_TRIAL_WARPS=1 LOCK_TRIAL_AT=1980 LOCK_TRIAL_TICKS=${4:-11420} LOCK_TRIAL_SECONDS=${SECONDS_MAX:-300} LOCK_TRIAL_TAKE_LOCKS=1 \
  LOCK_TRIAL_CROSS="${CROSS:-95:x:3720,47:y:<192,95:vy:3.2,244:y:<256}" \
  LOCK_TRIAL_SNAP=${SNAP-162:12300:50:52} \
  sh recomp/run_trials.sh $R $R/base.pad $PWD/$2 $PWD/$R/trials.jsonl ${3:-1}
echo "wall $(( $(date +%s) - start )) s"
