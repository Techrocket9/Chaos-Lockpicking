// DRAFT, not installed and not run. General per-update log for smm2recomp (v3.0.3), in the style of
// recomp_patches/lockhook.c. apply.sh would copy it to recomp/games/smm2/simhook.c; see README.md here first.
//
// SIM_OUT=<file>: one record per player update (the pad-script clock), written at the player's update:
//   u32 'SIM1', i32 pad position (-1 before the script starts), u32 buttons, u32 n,
//   switch state (16 bytes): u32 P timer, u32 second timer, u8 P active, u8 P press request, u8 ON/OFF (1 = ON),
//     u8 ON/OFF toggle request, u8 ON/OFF cooldown, u8 present (0 = no switch-state object yet), u8 x 2 zero,
//   f32 player x, y,
//   then n x { u64 actor, u64 vtable, f32 x, f32 y, u32 word at +0x58, u32 call count this update }.
// The n actors are those that entered the game's despawn check (main+0x8d98c0, x0 = actor) since the previous record,
// in first-call order, each sampled at its first call. That function is reached from 36 call sites in actor code, so it
// sees enemies and gizmos; whether it sees every class a design uses has to be checked per class (compare with
// LOCK_ACT_OUT for the Magikoopas).
//
// Addresses (offsets in main, v3.0.3), found in stage 0 (research/secure_hash/stage0_findings.md):
//   0x2bf8d58  pointer to the switch-state object: +0x20 P timer, +0x24 second timer, +0x28 P active,
//              +0x29 P press request, +0x2a ON/OFF state, +0x2b ON/OFF toggle request, +0x2c ON/OFF cooldown
//   0x8d98c0   despawn check (the v1.0.0 function at 0x2d30)
//   +0x230/+0x234 of an actor: position floats (as in lockhook.c)
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "../../runtime/hle.h"
#include "../../runtime/padscript.h"

#define SWITCH_STATE_PTR (MAIN_BASE + 0x2bf8d58ull)
#define MAX_ACT 512

static struct Act { uint64_t actor, vtable; float x, y; uint32_t w58, calls; } act[MAX_ACT];
static int nact;

// patches_append.py calls this at the entry of main+0x8d98c0
void sim_actor_hook(Cpu *c) {
    if (!ENV("SIM_OUT")) return;
    uint64_t a = c->x[0];
    if (!a) return;
    for (int i = 0; i < nact; i++)
        if (act[i].actor == a) { act[i].calls++; return; }
    if (nact == MAX_ACT) return;
    struct Act *r = &act[nact++];
    r->actor = a;
    r->vtable = LD64(a);
    memcpy(&r->x, (void *)(uintptr_t)(a + 0x230), 8);
    r->w58 = LD32(a + 0x58);
    r->calls = 1;
}

// trace.c calls this at each update of the followed player (next to lock_player_frame)
void sim_player_frame(Cpu *c, uint64_t player) {
    (void)c;
    static FILE *out;
    const char *path = ENV("SIM_OUT");
    if (!path) return;
    if (!out) {
        out = fopen(path, "wb");
        if (!out) FATAL("[sim] %s: cannot create\n", path);
        setvbuf(out, NULL, _IOFBF, 1 << 20);
    }
    struct { uint32_t magic; int32_t pos; uint32_t btn, n; uint32_t ptimer, timer2; uint8_t f[8]; float px, py; } h;
    memset(&h, 0, sizeof h);
    h.magic = 0x314D4953;  // 'SIM1'
    h.pos = padscript_active() ? (int32_t)padscript_pos() : -1;
    h.btn = padscript_active() ? (uint32_t)padscript_buttons() : 0;
    h.n = (uint32_t)nact;
    uint64_t sw = LD64(SWITCH_STATE_PTR);
    if (sw) {
        h.ptimer = LD32(sw + 0x20);
        h.timer2 = LD32(sw + 0x24);
        for (int i = 0; i < 5; i++) h.f[i] = LD8(sw + 0x28 + i);
        h.f[5] = 1;
    }
    memcpy(&h.px, (void *)(uintptr_t)(player + 0x230), 8);
    fwrite(&h, sizeof h, 1, out);
    fwrite(act, sizeof act[0], (size_t)nact, out);
    nact = 0;
    fflush(out);  // (the trace's exit is _exit: keep earlier updates)
}
