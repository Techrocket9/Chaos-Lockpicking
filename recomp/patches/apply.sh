#!/bin/sh
# Install the Chaos-Lockpicking hooks into the smm2recomp clone (idempotent), then rebuild with:
#   make -C reference/smm2recomp/recomp smm2 DUMP_ROOT=$PWD/extracted/dump
cd "$(dirname "$0")/../.." && R=reference/smm2recomp/recomp/games/smm2
cp recomp/patches/lockhook.c $R/lockhook.c
# patches_append.py is everything in patches.py from the first "# ---" line that names lockhook.c on: replaced each time
perl -0pi -e 's/\n*# --- [^\n]*games\/smm2\/lockhook\.c.*\z/\n/s' $R/patches.py && cat recomp/patches/patches_append.py >> $R/patches.py
# LOCK_TRIALS (lockhook.c): the player hook's clock, trace and mods stand still while a trial runs
grep -q lock_trial_active $R/trace.c || perl -0pi -e 's/(void smm2_player_hook\(Cpu \*c\) \{\n)/$1    { extern int lock_trial_active; if (lock_trial_active) return; }  \/\/ (Chaos-Lockpicking: lockhook.c)\n/' $R/trace.c
grep -q lock_trial_active $R/trace.c || { echo "apply.sh: could not patch smm2_player_hook in $R/trace.c" >&2; exit 1; }
grep -q lock_player_frame $R/trace.c || perl -0pi -e 's/(    smm1_extras_player_frame\(\);\n)/$1    { extern void lock_player_frame(Cpu *, uint64_t); lock_player_frame(c, self); }  \/\/ (Chaos-Lockpicking: lockhook.c)\n/' $R/trace.c
# LOCK_HIDE_TITLE=1 (titlehide.c): the title layout is not drawn. Called from the title-letters mod's override of the
# title page's Wait state, after the game's own state function (the dispatcher runs only the first override of an address).
cp recomp/patches/titlehide.c $R/titlehide.c
T=$R/mods/title_letters/title_letters.c
grep -q lock_title_wait $T || perl -0pi -e 's/(guest_call_orig\(c, T_WAIT\); title_frame\(c, o, ST_WAIT\);) \}/$1 { extern void lock_title_wait(Cpu *, uint64_t); lock_title_wait(c, o); } }  \/\/ (Chaos-Lockpicking: titlehide.c)/' $T
grep -q lock_title_wait $T || { echo "apply.sh: could not patch t_wait in $T" >&2; exit 1; }
# LOCK_SKIP_INTRO=1 (lockhook.c lock_frame): called once per game frame, beside the quick-retry mod's own frame call.
F=$R/mods/smm1/flow.c
grep -q lock_frame $F || perl -0pi -e 's/(    quick_retry_frame\(\);\n)/$1    { extern void lock_frame(void); lock_frame(); }  \/\/ (Chaos-Lockpicking: lockhook.c)\n/' $F
grep -q lock_frame $F || { echo "apply.sh: could not patch $F" >&2; exit 1; }
# LOCK_KEYLOG's left stick: an accessor appended to the runtime's input code.
I=reference/smm2recomp/recomp/runtime/hle/input.c
grep -q lock_left_stick $I || printf '\n// (Chaos-Lockpicking: lockhook.c LOCK_KEYLOG) the left stick as the game is given it, keyboard plus first controller\nvoid lock_left_stick(int32_t *x, int32_t *y) { *x = clamp_axis(key_lx + pad_lx); *y = clamp_axis(key_ly + pad_ly); }\n' >> $I
# LOCK_TRIALS puts guest memory back between trials, so the game finalizes the same GPU objects again and again:
# while a trial runs their host-side records are leaked instead of freed (a second free aborted the process).
N=reference/smm2recomp/recomp/runtime/nvn
for f in objects.c cmdbuf.c; do
    grep -q lock_trial_active $N/$f || perl -pi -e 's/^(NVN\(nvn(MemoryPool|Sync|Texture|Sampler|Program|CommandBuffer)Finalize\) \{)/$1 { extern int lock_trial_active; if (lock_trial_active) return; }  \/\/ (Chaos-Lockpicking: lockhook.c)\n   /' $N/$f
done
grep -q lock_trial_active $N/objects.c || { echo "apply.sh: could not patch $N/objects.c" >&2; exit 1; }
# LOCK_TRIALS forks while the audio and heap threads run: their locks are taken across the fork (lockhook.c), so a
# child never inherits one that another thread held.
A=reference/smm2recomp/recomp/runtime/services/audio.c
grep -q lock_audio_fork $A || cat >> $A <<'EOT'

// (Chaos-Lockpicking: lockhook.c LOCK_TRIALS) every audio lock, taken (1) before a fork and released (0) after it
void lock_audio_fork(int take) {
    if (take) pthread_mutex_lock(&g_track_lock);
    for (int i = 0; i < 8; i++) {
        if (g_rens[i]) { if (take) pthread_mutex_lock(&g_rens[i]->lock); else pthread_mutex_unlock(&g_rens[i]->lock); }
        if (g_outs[i]) { if (take) pthread_mutex_lock(&g_outs[i]->lock); else pthread_mutex_unlock(&g_outs[i]->lock); }
    }
    if (!take) pthread_mutex_unlock(&g_track_lock);
}
EOT
HP=reference/smm2recomp/recomp/runtime/hle/heaps.c
grep -q lock_heaps_fork $HP || printf '\n// (Chaos-Lockpicking: lockhook.c LOCK_TRIALS) the unit heap lock, taken (1) before a fork and released (0) after it\nvoid lock_heaps_fork(int take) { if (take) pthread_mutex_lock(&g_unit_lock); else pthread_mutex_unlock(&g_unit_lock); }\n' >> $HP
# LOCK_TRIAL_TAKE_LOCKS (lockhook.c lock_trial_take): a forked trial takes a guest mutex whose owner is a thread it does not have.
K=reference/smm2recomp/recomp/runtime/kernel.c
grep -q lock_trial_take $K || perl -0pi -e 's/(    KThread \*t = t_cur;\n    t->wait_kind = WAIT_MUTEX;)/    { extern int lock_trial_take(void); if (lock_trial_take()) { __atomic_store_n(u32p(addr), tag, __ATOMIC_SEQ_CST); pthread_mutex_unlock(&g_klock); return R_OK; } }  \/\/ (Chaos-Lockpicking: lockhook.c)\n$1/' $K
grep -q lock_trial_take $K || { echo "apply.sh: could not patch $K" >&2; exit 1; }
