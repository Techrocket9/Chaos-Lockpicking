#!/bin/sh
# Play the lock course by hand in smm2recomp (title-screen play, visible window, sound on).
# Usage: sh play_room.sh [unlocked]     "unlocked" uses the diagnostic copy whose sub-area camera follows Mario
#        (extracted/title_mod_camfree, see AGENTS.md "The blind room"); without it, the course as served.
# A controller works as it is. Keyboard: arrows = d-pad, K = A, J = B, I = Y, E = R (spin), Q = L. Don't press L and R
# together: on the title screen that opens the game's menu. Dying restarts the course in about a second (the
# recomp's quick-retry mod). The boot intro is skipped. Every update's buttons and Mario's position go to
# extracted/play/keys-<time>.txt, the game's own log to game-<time>.log beside it (read_keylog.py summarises the keys).
P=$(cd "$(dirname "$0")/../.." && pwd); R=$P/reference/smm2recomp/recomp
MOD=$P/extracted/title_mod; [ "${1:-}" = unlocked ] && MOD=$P/extracted/title_mod_camfree
mkdir -p "$P/extracted/play"; T=$(date +%m%d-%H%M%S); LOG=$P/extracted/play/keys-$T.txt
echo "input log: $LOG   game log: $P/extracted/play/game-$T.log"
cd "$R/private/smm2" && exec env RECOMP_QUICK_RETRY=1 LOCK_SKIP_INTRO=1 LOCK_KEYLOG="$LOG" RECOMP_NO_UPDATE_CHECK=1 LOCK_HIDE_TITLE=1 SMM2_SEED=4 SMM2_SEED_ALL=1 RECOMP_MOD_DIR="$MOD" \
  "$R/build/smm2/smm2recomp" extracted > "$P/extracted/play/game-$T.log" 2>&1
