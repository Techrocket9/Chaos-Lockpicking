#!/bin/sh
# DRAFT. Installs simhook.c into the smm2recomp clone the same way recomp/patches/apply.sh installs lockhook.c.
# It changes files in reference/smm2recomp that the other session builds from, and needs a rebuild
# (make -C reference/smm2recomp/recomp smm2 DUMP_ROOT=$PWD/extracted/dump). Do not run it without
# checking that nobody else is building or running the recomp. It has never been run.
set -e
cd "$(dirname "$0")/../../.." && R=reference/smm2recomp/recomp/games/smm2
grep -q lock_player_frame $R/trace.c || { echo "install recomp/patches first (lockhook.c)"; exit 1; }
cp research/secure_hash/recomp_hook/simhook.c $R/simhook.c
grep -q sim_actor_hook $R/patches.py || cat research/secure_hash/recomp_hook/patches_append.py >> $R/patches.py
grep -q sim_player_frame $R/trace.c || perl -0pi -e 's/(    \{ extern void lock_player_frame\(Cpu \*, uint64_t\); lock_player_frame\(c, self\); \}[^\n]*\n)/$1    { extern void sim_player_frame(Cpu *, uint64_t); sim_player_frame(c, self); }  \/\/ (Chaos-Lockpicking: simhook.c)\n/' $R/trace.c
echo "installed; check that $R/game.mk compiles simhook.c (lockhook.c is the model), then rebuild"
