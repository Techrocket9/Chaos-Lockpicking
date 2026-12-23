// Chaos-Lockpicking instrumentation for smm2recomp (copied to recomp/games/smm2/lockhook.c).
//
// LOCK_RNG_OUT=<file>: one 80-byte record per sead::Random::getU32 call (both copies in main, v3.0.3:
// main+0x186240 and main+0x29a150), written before the generator advances:
//   i64 pad-script position (player updates so far; -1 before the first), u64 return address, u64 generator object,
//   u32 x, y, z, w (state before the call), u64 x19..x23 at the call (to tell which actor drew).
#include <stdatomic.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "../../runtime/hle.h"
#include "../../runtime/padscript.h"

static FILE *rng_out;

// The Magikoopas: registered when each draws its first wait (the call returning to main+0x1134d18 has the actor in
// x19, v3.0.3). LOCK_ACT_OUT=<file>: one record per player update once any is registered:
//   i64 pad-script position, f32 player x, y, u32 buttons, u32 n, then n x (u64 actor, u64 its first 8 bytes (vtable),
//   f32 x, y, u32 word at +0x58, u32 word at +0x518).
#define KAMECK_INIT_RET (MAIN_BASE + 0x1134d18ull)
static uint64_t kameck[64];
static int nkameck;
static int64_t kameck_pos = -1;
static uint64_t other[96];
static int nother;
static int64_t nother_pos = -2;

// LOCK_SKIP_INTRO=1: until the first player update, frames run unshown and unpaced (runtime/nvn/objects.c
// g_present_hidden), so the boot intro before the title course goes by in a few seconds.
// LOCK_KEYLOG=<file>: one text line per player update: update count, button bits the player presses on the keyboard or
// a controller (hex, nn::hid bits), Mario's x and y, the left stick's x and y. For looking at hand play afterwards (read_keylog.py).
extern _Atomic int g_present_hidden;
uint64_t input_player_buttons(void);
void lock_left_stick(int32_t *x, int32_t *y);   // (added to runtime/hle/input.c by apply.sh)
static int seen_player;

// Once per game frame (called from mods/smm1/flow.c beside quick_retry_frame; apply.sh adds the call).
void lock_frame(void) {
    if (!seen_player && ENV("LOCK_SKIP_INTRO")) atomic_store(&g_present_hidden, 3);
}

void lock_rng_hook(Cpu *c) {
    const char *path = ENV("LOCK_RNG_OUT");
    if (!path) return;
    if (!rng_out) {
        rng_out = fopen(path, "wb");
        if (!rng_out) FATAL("[lock] %s: cannot create\n", path);
        setvbuf(rng_out, NULL, _IOFBF, 1 << 20);
    }
    struct { int64_t pos; uint64_t lr, obj; uint32_t s[4]; uint64_t reg[5]; } r;
    r.pos = padscript_active() ? padscript_pos() : -1;
    r.lr = c->x[30];
    if (r.lr == KAMECK_INIT_RET) {
        if (kameck_pos != r.pos) { nkameck = 0; kameck_pos = r.pos; }  // (a new course start)
        if (nkameck < 64) kameck[nkameck++] = c->x[19];
    }
    // every actor that draws at main+0x128712c on the Magikoopas' first update (Koopas, bob-ombs, ...): LOCK_ACT_OUT
    // lists them after the Magikoopas
    if (r.lr == MAIN_BASE + 0x128712cull && (nkameck == 0 || kameck_pos == r.pos)) {
        if (nother_pos != r.pos) { nother = 0; nother_pos = r.pos; }
        if (nother < 96) other[nother++] = c->x[19];
    }
    r.obj = c->x[0];
    for (int i = 0; i < 4; i++) r.s[i] = LD32(c->x[0] + 4 * i);
    for (int i = 0; i < 5; i++) r.reg[i] = c->x[19 + i];
    static int64_t last_pos = -2;
    if (r.pos != last_pos) { fflush(rng_out); last_pos = r.pos; }  // (the trace's exit is _exit: keep earlier updates)
    fwrite(&r, sizeof r, 1, rng_out);
}

// LOCK_WARP="N:x:y" (pixels, 16 per tile): at pad-script position N the followed player is moved there
// (position +0x230/+0x234 and its two previous-position copies +0x304/+0x308, +0x310/+0x314; v3.0.3 offsets).
static void act_record(uint64_t player) {
    static FILE *out;
    const char *path = ENV("LOCK_ACT_OUT");
    if (!path || !nkameck) return;
    if (!out && !(out = fopen(path, "wb"))) FATAL("[lock] %s: cannot create\n", path);
    int64_t pos = padscript_pos();
    uint32_t btn = (uint32_t)padscript_buttons(), n = (uint32_t)nkameck;
    fwrite(&pos, 8, 1, out), fwrite((void *)(uintptr_t)(player + 0x230), 8, 1, out), fwrite(&btn, 4, 1, out), fwrite(&n, 4, 1, out);
    uint64_t all[160]; int na = 0;
    for (int i = 0; i < nkameck; i++) all[na++] = kameck[i];
    if (nother_pos == kameck_pos) for (int i = 0; i < nother; i++) {
        int dup = 0;
        for (int j = 0; j < nkameck; j++) dup |= kameck[j] == other[i];
        if (!dup) all[na++] = other[i];
    }
    n = (uint32_t)na;
    fseek(out, -4, SEEK_CUR), fwrite(&n, 4, 1, out);
    for (int i = 0; i < na; i++) {
        uint64_t a = all[i];
        fwrite(&a, 8, 1, out), fwrite((void *)(uintptr_t)a, 8, 1, out), fwrite((void *)(uintptr_t)(a + 0x230), 8, 1, out);
        fwrite((void *)(uintptr_t)(a + 0x58), 4, 1, out), fwrite((void *)(uintptr_t)(a + 0x518), 4, 1, out);
    }
    fflush(out);
}

// ---- the area's actors (v3.0.3 offsets, from the recomp's own mods/title_letters/spawn.c) -------------------------
// actor: +0x30 serial (new for each actor made), +0x38 profile (-> +0x10 id, +0x14 kind: 1 enemy, 2 item, 3 object),
// +0x48 its area, +0x52 set when it has left the live list, +0x230 x, y, z (px, y up, feet), +0x23c vx, vy.
// area: +0x118 the live actors, a list {prev, next}; +0x12c the link's offset inside an actor.
#include <sys/mman.h>
#include <string.h>
static int heap_ptr(uint64_t a) { return a >= HEAP_BASE && a < HEAP_BASE + HEAP_MAX - 0x2000 && !(a & 7); }
static uint32_t rd32(uint64_t a) { return *(volatile uint32_t *)(uintptr_t)a; }
static uint64_t rd64(uint64_t a) { return *(volatile uint64_t *)(uintptr_t)a; }
static int actor_profile(uint64_t a) {
    uint64_t pr = rd64(a + 0x38);
    return pr >= MAIN_BASE && pr < MAIN_BASE + 0x2e74000ull ? (int)rd32(pr + 0x10) : -1;
}

// LOCK_COUNT_ADDR=<hex guest address>: a u32 copied into every LOCK_LIVE_OUT record (the clear-condition counter,
// found per course with LOCK_SCAN).
static uint32_t count_now(void) {
    static uint64_t addr; static int tried;
    if (!tried) { tried = 1; const char *e = ENV("LOCK_COUNT_ADDR"); if (e) addr = strtoull(e, NULL, 16); }
    return heap_ptr(addr & ~7ull) ? rd32(addr) : 0xffffffffu;
}

// LOCK_LIVE_OUT=<file>: one record per player update from LOCK_LIVE_FROM (default 0) on:
//   i64 pad-script position, f32 player x, y, u32 counter (LOCK_COUNT_ADDR, else 0xffffffff), u32 n, then n x 28 bytes
//   {u32 serial, u16 profile id, u8 the byte at +0x52, u8 the byte at +0x521, f32 x, y, vx, vy, u32 word at +0x520}
// for every live actor of the player's area, or only those whose profile id is in LOCK_LIVE_IDS (comma separated).
static int live_nids, live_ids[64];
static void live_dump(FILE *out, uint64_t player, int64_t pos) {
    uint64_t area = rd64(player + 0x48);
    struct { int64_t pos; float px, py; uint32_t count, n; } h = {pos, 0, 0, count_now(), 0};
    memcpy(&h.px, (void *)(uintptr_t)(player + 0x230), 8);
    static struct { uint32_t serial; uint16_t prof; uint8_t parked, b521; float x, y, vx, vy; uint32_t w520; } rec[4096];
    if (heap_ptr(area)) {
        uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
        for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && h.n < 4096 && guard < 8192; l = rd64(l + 8), guard++) {
            uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a), keep = live_nids == 0;
            for (int i = 0; i < live_nids; i++) keep |= live_ids[i] == id;
            if (!keep) continue;
            rec[h.n].serial = rd32(a + 0x30); rec[h.n].prof = (uint16_t)id;
            { static uint8_t seen[0x200];   // each profile's class, once, for finding its code
              if (id >= 0 && id < 0x200 && !seen[id]) { seen[id] = 1; LOG("[lock] profile %d: vtable main+%#llx, +0x3f8 -> main+%#llx\n", id,
                  (unsigned long long)(rd64(a) - MAIN_BASE), (unsigned long long)(rd64(a + 0x3f8) - MAIN_BASE)); } }
            rec[h.n].parked = *(volatile uint8_t *)(uintptr_t)(a + 0x52); rec[h.n].b521 = *(volatile uint8_t *)(uintptr_t)(a + 0x521);
            memcpy(&rec[h.n].x, (void *)(uintptr_t)(a + 0x230), 8); memcpy(&rec[h.n].vx, (void *)(uintptr_t)(a + 0x23c), 8);
            rec[h.n].w520 = rd32(a + 0x520); h.n++;
        }
    }
    fwrite(&h, sizeof h, 1, out); fwrite(rec, sizeof rec[0], h.n, out);
}
// The memory dump, one record per live actor of the chosen profiles in the player's area:
//   {i64 update, u64 guest address, u32 serial, u16 profile, u16 n} and the actor's first n bytes
// (levels/3V8-C74-BMF/memtrace.py reads it). Written by LOCK_TRIAL_DUMP (in a trial) and LOCK_MEM_OUT (a plain run).
// With list_prof/list_off set, each dumped actor of profile list_prof is followed by one more record for the sead list
// whose head is at its +list_off (next at +8; a node's +0x10 is a collision shape, whose +0x188 is its actor; the
// seesaw's riders, profile 24, +0x6f0): serial = the actor's serial | 0x80000000, profile 0xffff, n = 0x100, the
// bytes 64 u32 serials of the actors on the list in its order (0 after the last; a node without an actor gives
// 0xffffffff).
typedef struct { int n, ids[32]; long len; int list_prof; long list_off; } MemSel;
static void mem_dump(FILE *mf, uint64_t player, int64_t pos, const MemSel *s) {
    uint64_t area = rd64(player + 0x48);
    if (!heap_ptr(area)) return;
    uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
    for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192; l = rd64(l + 8), guard++) {
        uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a), keep = 0;
        for (int i = 0; i < s->n; i++) keep |= s->ids[i] == id;
        if (!keep || !heap_ptr((a + s->len) & ~7ull)) continue;
        struct { int64_t pos; uint64_t addr; uint32_t serial; uint16_t prof, n; } mh = {pos, a, rd32(a + 0x30), (uint16_t)id, (uint16_t)s->len};
        fwrite(&mh, sizeof mh, 1, mf); fwrite((void *)(uintptr_t)a, 1, s->len, mf);
        if (s->list_off && id == s->list_prof) {
            uint32_t ser[64] = {0}; int k = 0, g = 0; uint64_t lh = a + (uint64_t)s->list_off;
            for (uint64_t nd = rd64(lh + 8); heap_ptr(nd) && nd != lh && k < 64 && g < 256; nd = rd64(nd + 8), g++) {
                uint64_t sh = rd64(nd + 0x10), ac = heap_ptr(sh) ? rd64(sh + 0x188) : 0;
                ser[k++] = heap_ptr(ac) ? rd32(ac + 0x30) : 0xffffffffu;
            }
            mh.serial |= 0x80000000u; mh.prof = 0xffff; mh.n = sizeof ser;
            fwrite(&mh, sizeof mh, 1, mf); fwrite(ser, 1, sizeof ser, mf);
        }
    }
}
// The choice of actors from <prefix>, <prefix>_LEN (default 0x800), <prefix>_LIST ("profile:offset", hex offset).
static void mem_sel(MemSel *s, const char *ids, const char *len, const char *list) {
    s->n = 0; s->len = len ? strtol(len, NULL, 0) : 0x800; s->list_prof = -1; s->list_off = 0;
    if (s->len < 0x40 || s->len > 0xff00) s->len = 0x800;
    for (const char *l = ids; l && *l && s->n < 32; ) { s->ids[s->n++] = atoi(l); l = strchr(l, ','); if (l) l++; }
    if (list) { s->list_prof = atoi(list); const char *c = strchr(list, ':'); if (c) s->list_off = strtol(c + 1, NULL, 16); }
}

// LOCK_MEM_OUT=<file>: the memory dump above in a plain run, after every player update from LOCK_MEM_FROM to
// LOCK_MEM_TO (default all), for the profiles in LOCK_MEM_IDS (comma separated), LOCK_MEM_LEN bytes of each
// (default 0x800), with LOCK_MEM_LIST="<profile>:<hex offset>" for a list of riders (see mem_dump). Taken when the
// player is updated, as LOCK_LIVE_OUT's records, so an actor updated after the player shows the previous update's state.
static void mem_record(uint64_t player) {
    static FILE *out; static int tried; static long from, to; static MemSel s;
    const char *path = ENV("LOCK_MEM_OUT");
    if (!path) return;
    if (!tried) {
        tried = 1;
        if (!(out = fopen(path, "wb"))) FATAL("[lock] %s: cannot create\n", path);
        setvbuf(out, NULL, _IOFBF, 1 << 22);
        from = ENV("LOCK_MEM_FROM") ? atol(ENV("LOCK_MEM_FROM")) : 0;
        to = ENV("LOCK_MEM_TO") ? atol(ENV("LOCK_MEM_TO")) : 1L << 40;
        mem_sel(&s, ENV("LOCK_MEM_IDS"), ENV("LOCK_MEM_LEN"), ENV("LOCK_MEM_LIST"));
    }
    int64_t pos = padscript_pos();
    if (pos < from || pos > to) return;
    mem_dump(out, player, pos, &s);
    if (pos % 64 == 0 || pos == to) fflush(out);   // (the trace's exit is _exit)
}

static void live_ids_once(void) {
    static int tried; if (tried) return; tried = 1;
    const char *l = ENV("LOCK_LIVE_IDS");
    while (l && *l && live_nids < 64) { live_ids[live_nids++] = atoi(l); l = strchr(l, ','); if (l) l++; }
}
static void live_record(uint64_t player) {
    static FILE *out; static int tried; static long from;
    const char *path = ENV("LOCK_LIVE_OUT");
    if (!path) return;
    if (!tried) {
        tried = 1;
        if (!(out = fopen(path, "wb"))) FATAL("[lock] %s: cannot create\n", path);
        setvbuf(out, NULL, _IOFBF, 1 << 20);
        const char *f = ENV("LOCK_LIVE_FROM"); from = f ? atol(f) : 0;
        live_ids_once();
    }
    int64_t pos = padscript_pos();
    if (pos < from) return;
    live_dump(out, player, pos);
    if (pos % 64 == 0) fflush(out);   // (the trace's exit is _exit)
}

// LOCK_DIE_OUT=<file>: one text line per call of the enemy base's death function (main+0x128e8f0: enemy, death info):
//   pad-script position, serial, profile id, x, y, the info's words at +0x10, +0x14, +0x24, and the serial and
//   profile id of the actor at the info's +0x8 (the attacker; -1 -1 without one), then the enemy's byte at +0x521.
// ---- trials (LOCK_TRIALS, below): deaths are kept in memory instead of LOCK_DIE_OUT
int lock_trial_active;                 // (trace.c's player hook does nothing while this is set)
static int64_t trial_pos;
static struct { int64_t pos; uint32_t serial; int prof; float x, y; int k10, k14; } tdie[64];
static int ntdie;
static int trial_stop;                 // set when the trial cannot succeed any more (LOCK_TRIAL_TILES)
static int ntiles, tiles[64][2];

void lock_enemy_die(Cpu *c) {
    static FILE *out; static int tried;
    if (lock_trial_active) {
        uint64_t e = c->x[0], info = c->x[1];
        if (ntdie < 64) {
            tdie[ntdie].pos = trial_pos; tdie[ntdie].serial = rd32(e + 0x30); tdie[ntdie].prof = actor_profile(e);
            memcpy(&tdie[ntdie].x, (void *)(uintptr_t)(e + 0x230), 8);
            tdie[ntdie].k10 = (int)rd32(info + 0x10); tdie[ntdie].k14 = (int)rd32(info + 0x14);
            // LOCK_TRIAL_TILES="x,y x,y ..." and LOCK_TRIAL_PROF=<id>: a death of that profile whose centre tile is more
            // than two grid steps from every listed tile ends the trial early (3V8-C74-BMF: a wasted Bob-omb)
            if (ntiles && tdie[ntdie].prof == atoi(ENV("LOCK_TRIAL_PROF") ? ENV("LOCK_TRIAL_PROF") : "136") && trial_pos > 2300) {
                int cx = (int)(tdie[ntdie].x / 16), cy = (int)((tdie[ntdie].y + 8) / 16), hit = 0;
                for (int i = 0; i < ntiles; i++) hit |= abs(tiles[i][0] - cx) + abs(tiles[i][1] - cy) <= 2;
                if (!hit) trial_stop = 1;
            }
            ntdie++;
        }
        return;
    }
    const char *path = ENV("LOCK_DIE_OUT");
    if (!path) return;
    if (!tried) { tried = 1; if (!(out = fopen(path, "w"))) FATAL("[lock] %s: cannot create\n", path); }
    uint64_t e = c->x[0], info = c->x[1], at = rd64(info + 8);
    int as = -1, ap = -1;
    if (heap_ptr(at)) { as = (int)rd32(at + 0x30); ap = actor_profile(at); }
    fprintf(out, "%lld %u %d %.2f %.2f %d %d %#x %d %d %#x\n", (long long)(padscript_active() ? padscript_pos() : -1),
            rd32(e + 0x30), actor_profile(e), *(float *)(uintptr_t)(e + 0x230), *(float *)(uintptr_t)(e + 0x234),
            (int)rd32(info + 0x10), (int)rd32(info + 0x14), rd32(info + 0x24), as, ap,
            *(volatile uint8_t *)(uintptr_t)(e + 0x521));
    fflush(out);
}

// LOCK_SCAN="N:v,N:v,...": find where a counter lives. At pad-script position N the heap words (u32, 4-aligned) equal
// to v are kept; each later pair keeps only the survivors that now hold its v. Survivors are logged after each step.
static void scan_step(void) {
    static int tried, nstep, step; static long at[16]; static uint32_t val[16];
    static uint64_t *cand; static size_t ncand;
    const char *s = ENV("LOCK_SCAN");
    if (!s) return;
    if (!tried) {
        tried = 1;
        while (*s && nstep < 16) { at[nstep] = strtol(s, (char **)&s, 10); if (*s == ':') s++; val[nstep++] = (uint32_t)strtoul(s, (char **)&s, 0); if (*s == ',') s++; }
    }
    if (step >= nstep || padscript_pos() != at[step]) return;
    if (step == 0) {
        size_t cap = 1 << 24; cand = malloc(cap * sizeof *cand);
        const size_t page = 0x4000, chunk = 0x1000000; static char vec[0x1000000 / 0x4000];
        for (uint64_t b = HEAP_BASE; b < HEAP_BASE + HEAP_MAX; b += chunk) {
            if (mincore((void *)(uintptr_t)b, chunk, vec)) continue;
            for (size_t p = 0; p < chunk / page; p++) {
                if (!(vec[p] & 1)) continue;
                const uint32_t *w = (const uint32_t *)(uintptr_t)(b + p * page);
                for (size_t i = 0; i < page / 4; i++) if (w[i] == val[0] && ncand < cap) cand[ncand++] = b + p * page + i * 4;
            }
        }
    } else {
        size_t k = 0;
        for (size_t i = 0; i < ncand; i++) if (rd32(cand[i]) == val[step]) cand[k++] = cand[i];
        ncand = k;
    }
    LOG("[lock] scan step %d (update %ld, value %u): %zu candidates\n", step, at[step], val[step], ncand);
    for (size_t i = 0; i < ncand && i < 24 && step > 0; i++) LOG("[lock]   %#llx\n", (unsigned long long)cand[i]);
    step++;
}

// ---- LOCK_TRIALS=<file>: many inputs from one boot (3V8-C74-BMF's chamber; see its README) ----------------------
// The scene's per-frame update is a virtual call at main+0x178ee68 (v3.0.3); patches.py routes it through lock_tick.
// On the frame where the pad-script position is LOCK_TRIAL_AT (default 2196: every ?-block hit, the big Bob-ombs about
// to explode), guest memory is copied once. Then for each line of the file ("name springs pswitches", two strings of
// 19 0/1 for tile x 4..22) the copy is put back, the items of the blocks NOT chosen are moved out of the course, and
// the scene update is called LOCK_TRIAL_TICKS (default 2750) times with nothing drawn. One JSON line per trial goes to
// LOCK_TRIALS_OUT: name, die (update, serial, profile, x, y, the death info's two kind words), ms. Then the process exits.
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <pthread.h>
extern Module g_modules[4];
extern int g_nmodules;
typedef struct { uint64_t addr; size_t len; uint8_t *copy; } Seg;
static Seg *segs; static int nsegs, capsegs; static size_t snap_bytes;
static void snap_range(uint64_t lo, uint64_t hi) {
    const size_t page = 0x4000, chunk = 0x1000000; static char vec[0x1000000 / 0x4000];
    for (uint64_t b = lo & ~(uint64_t)(page - 1); b < hi; b += chunk) {
        size_t n = (hi - b < chunk ? hi - b : chunk); n = (n + page - 1) & ~(page - 1);
        if (mincore((void *)(uintptr_t)b, n, vec)) continue;
        for (size_t p = 0; p < n / page; ) {
            if (!(vec[p] & 1)) { p++; continue; }
            size_t q = p; while (q < n / page && (vec[q] & 1)) q++;
            if (nsegs == capsegs) { capsegs = capsegs ? capsegs * 2 : 1024; segs = realloc(segs, capsegs * sizeof *segs); }
            Seg *g = &segs[nsegs++]; g->addr = b + p * page; g->len = (q - p) * page; g->copy = malloc(g->len);
            if (!g->copy) FATAL("[lock] trials: no memory for the snapshot\n");
            memcpy(g->copy, (void *)(uintptr_t)g->addr, g->len); snap_bytes += g->len; p = q;
        }
    }
}
// LOCK_TRIAL_HEAPDUMP=<file>, LOCK_TRIAL_HEAPDUMP_AT=<update> (default: the trial's last): in a trial, after that
// update, every mapped page of the guest heap and of the modules' data is written to <file> as records
// {u64 guest address, u64 length} + bytes (tools/read_heapdump.py). For following pointers out of the actors: the
// static collision grid, managers, tables. One trial at a time; the file is a few hundred MB to a few GB.
static void heap_dump_range(FILE *f, uint64_t lo, uint64_t hi) {
    const size_t page = 0x4000, chunk = 0x1000000; static char vec[0x1000000 / 0x4000];
    for (uint64_t b = lo & ~(uint64_t)(page - 1); b < hi; b += chunk) {
        size_t n = (hi - b < chunk ? hi - b : chunk); n = (n + page - 1) & ~(page - 1);
        if (mincore((void *)(uintptr_t)b, n, vec)) continue;
        for (size_t p = 0; p < n / page; ) {
            if (!(vec[p] & 1)) { p++; continue; }
            size_t q = p; while (q < n / page && (vec[q] & 1)) q++;
            uint64_t h[2] = {b + p * page, (q - p) * page};
            fwrite(h, 8, 2, f); fwrite((void *)(uintptr_t)h[0], 1, h[1], f); p = q;
        }
    }
}
static void heap_dump(const char *path) {
    FILE *f = fopen(path, "wb"); if (!f) return;
    setvbuf(f, NULL, _IOFBF, 1 << 22);
    heap_dump_range(f, HEAP_BASE, HEAP_BASE + HEAP_MAX);
    for (int i = 0; i < g_nmodules; i++) heap_dump_range(f, g_modules[i].base + g_modules[i].data_off, g_modules[i].base + g_modules[i].size);
    fclose(f);
}
static void snapshot_take(void) {
    snap_range(HEAP_BASE, HEAP_BASE + HEAP_MAX);
    for (int i = 0; i < g_nmodules; i++) snap_range(g_modules[i].base + g_modules[i].data_off, g_modules[i].base + g_modules[i].size);
    LOG("[lock] trials: snapshot of %d runs, %.1f MB\n", nsegs, snap_bytes / 1048576.0);
}
static void snapshot_restore(void) { for (int i = 0; i < nsegs; i++) memcpy((void *)(uintptr_t)segs[i].addr, segs[i].copy, segs[i].len); }
static double now_ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static uint64_t g_player;   // (lock_player_frame)

static void trial_items(const char *springs, const char *pswitches) {
    uint64_t area = rd64(g_player + 0x48); if (!heap_ptr(area)) return;
    uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
    for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192; l = rd64(l + 8), guard++) {
        uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a);
        if (id != 48 && id != 49) continue;
        float x = *(float *)(uintptr_t)(a + 0x230), y = *(float *)(uintptr_t)(a + 0x234);
        int k = (int)(x / 16) - 4; const char *m = id == 48 ? springs : pswitches;
        if (y < 1900 || k < 0 || k > 18 || m[k] == '1') continue;      // (the claws' springs and the track P-switch stay)
        static const int yo[] = {0x234, 0x308, 0x314};                  // position and its two previous-position copies
        for (int i = 0; i < 3; i++) *(float *)(uintptr_t)(a + yo[i]) = -200.f;
    }
}

// A forked child has no worker threads. The job queues have a mode of their own for that: with the byte at +0x8c
// set, "begin" (main+0x29df00, queue at x0) runs the queued jobs on the calling thread. So in a child that byte is set
// on entry to begin, and "run and wait" (main+0x29e0b0) only clears the pending count (+0x88), as it does at its end,
// instead of waiting for events nobody will set. patches.py calls these at each function's first instruction.
static int lock_trial_child;
// LOCK_TRIAL_TAKE_LOCKS=1: a forked trial that would wait for a guest mutex takes it instead (runtime/kernel.c
// svc_arbitrate_lock, patched by apply.sh). The mutex's owner is a thread the child does not have, so the wait would
// never end (RRB-LMG-Q4G: the sound code under an enemy's death, two forks in nine, each lost to LOCK_TRIAL_SECONDS).
int lock_trial_take(void) { static int on = -1; if (on < 0) on = ENV("LOCK_TRIAL_TAKE_LOCKS") != NULL; return on && lock_trial_child; }
void lock_jq_begin(Cpu *c) { if (lock_trial_child) *(volatile uint8_t *)(uintptr_t)(c->x[0] + 0x8c) = 1; }
int lock_jq(Cpu *c) {
    if (!lock_trial_child) return 0;
    *(volatile uint32_t *)(uintptr_t)(c->x[0] + 0x88) = 0;
    return 1;
}

// Each actor's update is a virtual call (vtable slot +0x48, actor in x0) inside the actor list's loop (main+0xd5f1f0),
// at main+0xd5f4e0 and, the form seen in play, main+0xd5f738; patches.py routes both through lock_actor. In a trial child:
//   LOCK_TRIAL_SKIP_PROF=<profile ids>  those actors' updates are not run (the call returns 0)
//   LOCK_TRIAL_FNPROF=<profile id>      the recomp's function-entry counter (runtime/fnprof.c) is on only inside that
//                                       profile's updates (-1: inside every actor's); the counts go to
//                                       LARECOMP_FNPROF_OUT when the trial ends. Needs LARECOMP_FNPROF=9000000:9000001.
// and every trial's JSON line gets "prof": {id: [ms, calls]}, the time spent in each profile's updates.
extern volatile int g_fnprof; extern void fnprof_frame(uint64_t);
static double prof_ms[512]; static long prof_calls[512]; static int prof_fn = -2; static uint8_t prof_skip[512];
static double now_ms(void);
static const uint32_t skippable[] = {0xda61e0, 0x3eb5f0, 0xdbd210, 0xda6830, 0xe4da80, 0xda4200, 0x639650, 0x8b9490, 0xe3b260, 0x13281b0,
                                     0x132ee70, 0xf98000, 0xe2a1e0, 0xe2aa70, 0x11daed0, 0x137f800, 0x63a540, 0x17a7f70};   // = SKIPPABLE
static uint8_t skip_fn[32]; static long skip_from; static int64_t trial_pos;
static void prof_setup(const char *name) {   // (a trial name ending "~<hex mask>" also skips the SKIPPABLE functions of those bits)
    const char *e = ENV("LOCK_TRIAL_FNPROF"); prof_fn = e ? atoi(e) : -3;
    for (const char *l = ENV("LOCK_TRIAL_SKIP_PROF"); l && *l; ) { int v = atoi(l); if (v >= 0 && v < 512) prof_skip[v] = 1; l = strchr(l, ','); if (l) l++; }
    for (const char *l = ENV("LOCK_TRIAL_SKIP_FN"); l && *l; ) {
        uint32_t v = (uint32_t)strtoul(l, NULL, 16); int hit = 0;
        for (unsigned i = 0; i < sizeof skippable / sizeof skippable[0]; i++) if (skippable[i] == v) skip_fn[i] = hit = 1;
        if (!hit) FATAL("[lock] LOCK_TRIAL_SKIP_FN: %#x has no hook (SKIPPABLE in patches_append.py)\n", v);
        l = strchr(l, ','); if (l) l++;
    }
    skip_from = ENV("LOCK_TRIAL_SKIP_FROM") ? atol(ENV("LOCK_TRIAL_SKIP_FROM")) : 0;
    { const char *t = strchr(name, '~'); unsigned long m = t ? strtoul(t + 1, NULL, 16) : 0; for (int i = 0; i < 32; i++) if (m >> i & 1) skip_fn[i] = 1; }
}
//   LOCK_TRIAL_SKIP_FN=<main offsets, hex>  those functions return at once (only the ones listed as SKIPPABLE in
//                                       patches_append.py have the hook); LOCK_TRIAL_SKIP_FROM=<update>: both kinds of
//                                       skipping start at that update (default: from the trial's first)
int lock_skip_fn(Cpu *c, int i) { (void)c; return lock_trial_active && skip_fn[i] && trial_pos >= skip_from; }
void lock_actor(Cpu *c, uint64_t target) {
    extern void guest_call_orig(Cpu *, uint64_t);
    if (!lock_trial_active) { guest_call_orig(c, target); return; }
    int id = actor_profile(c->x[0]); if (id < 0 || id >= 512) id = 511;
    if (prof_skip[id] && trial_pos >= skip_from) { c->x[0] = 0; return; }
    double t0 = now_ms();
    if (prof_fn == id || prof_fn == -1) g_fnprof = 1;
    guest_call_orig(c, target);
    g_fnprof = 0;
    prof_ms[id] += now_ms() - t0; prof_calls[id]++;
}

// ---- a list of warps (LOCK_WARPS in a plain run; each trial's own list with LOCK_TRIAL_WARPS) ----------------------
// "N:x:y,N:x:y,..." (pixels, as LOCK_WARP; up to 512): the followed player is put at x, y on pad-script position N.
// For placing a standing Mario where a code wants him (RRB-LMG-Q4G: under a ?-block before a spring's pass) without
// scripting the way there. Velocities are left alone, so warp him only while he stands.
// "N:x:y:j" (trials only, where no pad is read): he is put there and then jumps: the player's state is changed to the
// jump state (3) by the game's own change-state function (main+0x15e3fb0 in v3.0.3, (player, state, 0); the address and
// the state number are from smm2-hooks, syms/main.sym and include/smm2/player.h, and checked by the jump itself). With no
// button held it is the shortest jump, which in a one-tile gap still bumps the block over his head (RRB-LMG-Q4G: the hidden block under the
// roof's coin blaster; checked against a real jump from the pad, levels/RRB-LMG-Q4G/warp_codes.md).
// "N:P:<profile>:<serial, 0 for every one>:<hex offset>:<kind>:<value>" is a poke, not a warp: before update N the word
// at that offset of each live actor of that profile in the player's area (of that serial only, if given) is changed:
// kind f adds the value to a float, i adds it to an i32, F and I set them. For changing one actor's state in a trial
// with everything else the same (RRB-LMG-Q4G: the seesaw's speed, 24 at +0x840; levels/RRB-LMG-Q4G/structure.md).
typedef struct { long at; float x, y; int jump; int pk, pprof, poff; uint32_t pser; double pval; } TWarp;
static TWarp warps[512];
static int nwarps;
static int warps_parse(const char *s) {   // the number of entries, -1 for a bad list
    int n = 0;
    while (s && *s) {
        if (n == 512) return -1;
        memset(&warps[n], 0, sizeof warps[n]);
        int prof; unsigned ser, off; char kind; double val;
        if (sscanf(s, "%ld:P:%d:%u:%x:%c:%lf", &warps[n].at, &prof, &ser, &off, &kind, &val) == 6) {
            if (!strchr("fFiI", kind)) return -1;
            warps[n].pk = kind; warps[n].pprof = prof; warps[n].pser = ser; warps[n].poff = (int)off; warps[n].pval = val;
        } else if (sscanf(s, "%ld:%f:%f", &warps[n].at, &warps[n].x, &warps[n].y) != 3) return -1;
        const char *e = strchr(s, ','); size_t len = e ? (size_t)(e - s) : strlen(s);
        warps[n].jump = !warps[n].pk && len > 2 && s[len - 2] == ':' && s[len - 1] == 'j';
        n++; s = e; if (s) s++;
    }
    return n;
}
static void pokes_apply(uint64_t player, long pos) {
    int any = 0;
    for (int w = 0; w < nwarps; w++) any |= warps[w].pk && warps[w].at == pos;
    uint64_t area = any ? rd64(player + 0x48) : 0;
    if (!heap_ptr(area)) return;
    uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
    for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192; l = rd64(l + 8), guard++) {
        uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a);
        for (int w = 0; w < nwarps; w++) {
            if (!warps[w].pk || warps[w].at != pos || warps[w].pprof != id || (warps[w].pser && warps[w].pser != rd32(a + 0x30))) continue;
            void *q = (void *)(uintptr_t)(a + (uint64_t)warps[w].poff);
            switch (warps[w].pk) {
            case 'f': *(float *)q += (float)warps[w].pval; break;
            case 'F': *(float *)q = (float)warps[w].pval; break;
            case 'i': *(int32_t *)q += (int32_t)warps[w].pval; break;
            case 'I': *(int32_t *)q = (int32_t)warps[w].pval; break;
            }
        }
    }
}
static void warps_apply(uint64_t player, long pos) {
    static const int xo[] = {0x230, 0x304, 0x310};
    pokes_apply(player, pos);
    for (int w = 0; w < nwarps; w++) {
        if (warps[w].at != pos || warps[w].pk) continue;
        for (int i = 0; i < 3; i++) {
            *(float *)(uintptr_t)(player + xo[i]) = warps[w].x;
            *(float *)(uintptr_t)(player + xo[i] + 4) = warps[w].y;
        }
    }
}

// LOCK_TRIAL_CROSS="prof:field:value,..." (up to 8 rules; field x, y, vx or vy, in pixels; value with a leading '<'
// for the other direction): in a trial, an event each time a live actor of that profile has the field at or above
// the value (below it, with '<') after an update and had it on the other side after the update before. The events go
// to the trial's line as "cross": [[update, rule, serial, x, y, vx, vy], ...]. From LOCK_TRIAL_CROSS_FROM (default 0).
static struct { int prof, field, below; float value; } crule[8];
static int ncrule; static long cross_from;
static struct { uint32_t serial; uint8_t used, have; float prev[8]; } ctab[2048];
static struct { int64_t pos; int rule; uint32_t serial; float v[4]; } cev[1024];
static int ncev;
static void cross_setup(void) {
    const char *s = ENV("LOCK_TRIAL_CROSS"); ncrule = 0; ncev = 0; memset(ctab, 0, sizeof ctab);
    cross_from = ENV("LOCK_TRIAL_CROSS_FROM") ? atol(ENV("LOCK_TRIAL_CROSS_FROM")) : 0;
    while (s && *s && ncrule < 8) {
        char f[8] = "", v[32] = ""; int prof;
        if (sscanf(s, "%d:%7[a-z]:%31[^,]", &prof, f, v) != 3) FATAL("[lock] LOCK_TRIAL_CROSS=prof:field:value,...\n");
        int fi = !strcmp(f, "x") ? 0 : !strcmp(f, "y") ? 1 : !strcmp(f, "vx") ? 2 : !strcmp(f, "vy") ? 3 : -1;
        if (fi < 0) FATAL("[lock] LOCK_TRIAL_CROSS: field %s (x, y, vx, vy)\n", f);
        crule[ncrule].prof = prof; crule[ncrule].field = fi; crule[ncrule].below = v[0] == '<';
        crule[ncrule].value = (float)atof(v + (v[0] == '<')); ncrule++;
        s = strchr(s, ','); if (s) s++;
    }
}
static void cross_step(uint64_t player, int64_t pos) {
    uint64_t area = rd64(player + 0x48);
    if (!ncrule || pos < cross_from || !heap_ptr(area)) return;
    uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
    for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192; l = rd64(l + 8), guard++) {
        uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a), any = 0;
        for (int r = 0; r < ncrule; r++) any |= crule[r].prof == id;
        if (!any) continue;
        uint32_t serial = rd32(a + 0x30), h = serial % 2048; int probe = 0;
        while (ctab[h].used && ctab[h].serial != serial && probe < 2048) { h = (h + 1) % 2048; probe++; }
        if (probe == 2048) continue;
        if (!ctab[h].used) { ctab[h].used = 1; ctab[h].serial = serial; ctab[h].have = 0; }
        float v[4]; memcpy(v, (void *)(uintptr_t)(a + 0x230), 8); memcpy(v + 2, (void *)(uintptr_t)(a + 0x23c), 8);
        for (int r = 0; r < ncrule; r++) {
            if (crule[r].prof != id) continue;
            float now = v[crule[r].field], was = ctab[h].prev[r]; int had = ctab[h].have >> r & 1;
            int hit = crule[r].below ? now < crule[r].value && was >= crule[r].value : now >= crule[r].value && was < crule[r].value;
            if (had && hit && ncev < 1024) { cev[ncev].pos = pos; cev[ncev].rule = r; cev[ncev].serial = serial; memcpy(cev[ncev].v, v, sizeof v); ncev++; }
            ctab[h].prev[r] = now; ctab[h].have |= (uint8_t)(1 << r);
        }
    }
}

// LOCK_TRIAL_SNAP="prof[+prof...]:first:step:count": in a trial, where every live actor of those profiles is after the
// updates first, first + step, ... (count of them), to the trial's line as "snap": [[update, serial, profile, x, y], ...]
// (pixels). For a slow variable that no crossing shows (RRB-LMG-Q4G: the Dry Bones' place on the seesaw's arm).
static struct { int prof[4], nprof; long first, step, count; } snaprule;
static struct { int64_t pos; uint32_t serial; int prof; float x, y; } sev[4096];
static int nsev;
static void snap_setup(void) {
    const char *s = ENV("LOCK_TRIAL_SNAP"); char ids[64] = ""; nsev = 0; memset(&snaprule, 0, sizeof snaprule);
    if (!s || !*s) return;
    if (sscanf(s, "%63[0-9+]:%ld:%ld:%ld", ids, &snaprule.first, &snaprule.step, &snaprule.count) != 4 || snaprule.step < 1)
        FATAL("[lock] LOCK_TRIAL_SNAP=prof[+prof...]:first:step:count\n");
    for (char *t = ids; *t && snaprule.nprof < 4; ) { snaprule.prof[snaprule.nprof++] = atoi(t); t = strchr(t, '+'); if (!t) break; t++; }
}
static void snap_step(uint64_t player, int64_t pos) {
    long k = pos - snaprule.first;
    if (!snaprule.nprof || k < 0 || k % snaprule.step || k / snaprule.step >= snaprule.count) return;
    uint64_t area = rd64(player + 0x48);
    if (!heap_ptr(area)) return;
    uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
    for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192; l = rd64(l + 8), guard++) {
        uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a), any = 0;
        for (int r = 0; r < snaprule.nprof; r++) any |= snaprule.prof[r] == id;
        if (!any || nsev >= 4096) continue;
        sev[nsev].pos = pos; sev[nsev].serial = rd32(a + 0x30); sev[nsev].prof = id;
        memcpy(&sev[nsev].x, (void *)(uintptr_t)(a + 0x230), 4); memcpy(&sev[nsev].y, (void *)(uintptr_t)(a + 0x234), 4); nsev++;
    }
}

// LOCK_TRIAL_FIELDS="prof:hexoff,prof:hexoff,..." (up to 8) with LOCK_TRIAL_FIELDS_OUT=<folder>: in a trial, the u32 at
// that offset of the first live actor of that profile after every update from LOCK_TRIAL_FIELDS_FROM (default 0), kept
// in memory (so a tree's forks carry the shared part along) and written whole as <folder>/<name>.fld when the trial's
// line is: {i64 first update, u32 fields, u32 updates} then updates x fields u32 (0xffffffff where there is no such
// actor). RRB-LMG-Q4G: the seesaw's angle and speed, "24:844,24:840".
static struct { int prof, off; } frule[8];
static int nfrule; static long fld_from, fld_n; static uint32_t *fld_buf; static long fld_cap;
static void fields_setup(void) {
    const char *s = ENV("LOCK_TRIAL_FIELDS"); nfrule = 0; fld_n = 0;
    fld_from = ENV("LOCK_TRIAL_FIELDS_FROM") ? atol(ENV("LOCK_TRIAL_FIELDS_FROM")) : 0;
    while (s && *s && nfrule < 8) {
        unsigned off;
        if (sscanf(s, "%d:%x", &frule[nfrule].prof, &off) != 2) FATAL("[lock] LOCK_TRIAL_FIELDS=prof:hexoff,...\n");
        frule[nfrule++].off = (int)off; s = strchr(s, ','); if (s) s++;
    }
}
static void fields_step(uint64_t player, int64_t pos) {
    uint64_t area = rd64(player + 0x48);
    if (!nfrule || pos < fld_from) return;
    if ((fld_n + 1) * nfrule > fld_cap) { fld_cap = fld_cap ? fld_cap * 2 : 1 << 18; fld_buf = realloc(fld_buf, (size_t)fld_cap * 4); if (!fld_buf) FATAL("[lock] fields: no memory\n"); }
    uint32_t *row = fld_buf + fld_n * nfrule; int got = 0;
    for (int r = 0; r < nfrule; r++) row[r] = 0xffffffffu;
    if (heap_ptr(area)) {
        uint64_t head = area + 0x118; int32_t off = (int32_t)rd32(area + 0x12c); int guard = 0;
        for (uint64_t l = rd64(head + 8); heap_ptr(l) && l != head && guard < 8192 && got != (1 << nfrule) - 1; l = rd64(l + 8), guard++) {
            uint64_t a = l - (uint64_t)(int64_t)off; int id = actor_profile(a);
            for (int r = 0; r < nfrule; r++) if (frule[r].prof == id && !(got >> r & 1)) { row[r] = rd32(a + (uint64_t)frule[r].off); got |= 1 << r; }
        }
    }
    fld_n++;
}
static void fields_write(const char *name) {
    const char *dir = ENV("LOCK_TRIAL_FIELDS_OUT");
    if (!nfrule || !dir) return;
    char fp[600]; snprintf(fp, sizeof fp, "%s/%s.fld", dir, name);
    FILE *f = fopen(fp, "wb"); if (!f) return;
    struct { int64_t first; uint32_t nf, n; } h = {fld_from, (uint32_t)nfrule, (uint32_t)fld_n};
    fwrite(&h, sizeof h, 1, f); fwrite(fld_buf, 4, (size_t)(fld_n * nfrule), f); fclose(f);
}

// One trial's result line (see lock_tick).
static void trial_line(const char *name, const char *sm, const char *pm, double t0, int wmode, int ofd) {
    static char line[1 << 19]; int len = snprintf(line, sizeof line, "{\"name\": \"%s\", \"springs\": \"%s\", \"pswitches\": \"%s\", \"ms\": %.0f, \"die\": [", name, sm, pm, now_ms() - t0);
    for (int i = 0; i < ntdie && len < 7800; i++)
        len += snprintf(line + len, sizeof line - len, "%s[%lld, %u, %d, %.9g, %.9g, %d, %d]", i ? ", " : "", (long long)tdie[i].pos, tdie[i].serial, tdie[i].prof,
                        tdie[i].x, tdie[i].y, tdie[i].k10, tdie[i].k14);
    if (ncrule) {
        len += snprintf(line + len, sizeof line - len, "], \"warps\": %d, \"cross\": [", wmode ? nwarps : -1);
        for (int i = 0; i < ncev && len < 200000; i++)
            len += snprintf(line + len, sizeof line - len, "%s[%lld, %d, %u, %.9g, %.9g, %.9g, %.9g]", i ? ", " : "", (long long)cev[i].pos, cev[i].rule,
                            cev[i].serial, cev[i].v[0], cev[i].v[1], cev[i].v[2], cev[i].v[3]);
    }
    if (nsev) {
        len += snprintf(line + len, sizeof line - len, "], \"snap\": [");
        for (int i = 0; i < nsev && len < 500000; i++)
            len += snprintf(line + len, sizeof line - len, "%s[%lld, %u, %d, %.9g, %.9g]", i ? ", " : "", (long long)sev[i].pos, sev[i].serial, sev[i].prof, sev[i].x, sev[i].y);
    }
    len += snprintf(line + len, sizeof line - len, "], \"prof\": {");
    for (int i = 0, k = 0; i < 512 && len < 8000; i++) if (prof_calls[i]) len += snprintf(line + len, sizeof line - len, "%s\"%d\": [%.1f, %ld]", k++ ? ", " : "", i, prof_ms[i], prof_calls[i]);
    len += snprintf(line + len, sizeof line - len, "}, \"end\": %lld}\n", (long long)trial_pos);
    if (write(ofd, line, len) != len) FATAL("[lock] trials: write failed\n");
    fields_write(name);
}

// LOCK_TRIAL_STOP_MISS=<n>: a trial ends early once n drops have been missed. A drop is an event of crossing rule 1
// with x within 0.6 tile of LOCK_TRIAL_STOP_X (default 232.5), and it is missed if no event of rule 0 comes 14 to 17
// updates after it (LOCK_TRIAL_STOP_WIN=lo:hi for another window; RRB-LMG-Q4G: the icicle leaving its place and a
// Goomba reaching its column; rules as trials.sh gives them). Judged 61 updates after the drop, looked at every 16
// updates. The line's "end" says where it stopped.
static void stop_check(void) {
    static int n = -1, lo = 14, hi = 17; static float sx;
    if (n < 0) {
        const char *e = ENV("LOCK_TRIAL_STOP_MISS"); n = e ? atoi(e) : 0; e = ENV("LOCK_TRIAL_STOP_X"); sx = e ? (float)atof(e) : 232.5f;
        e = ENV("LOCK_TRIAL_STOP_WIN"); if (e && sscanf(e, "%d:%d", &lo, &hi) != 2) FATAL("[lock] LOCK_TRIAL_STOP_WIN=lo:hi\n");
    }
    if (n <= 0 || (trial_pos & 15)) return;
    int miss = 0;
    for (int i = 0; i < ncev; i++) {
        float dx = cev[i].v[0] / 16 - sx;
        if (cev[i].rule != 1 || dx >= 0.6f || dx <= -0.6f || trial_pos < cev[i].pos + 61) continue;
        int ok = 0;
        for (int j = 0; j < ncev && !ok; j++) if (cev[j].rule == 0) { long d = (long)(cev[j].pos - cev[i].pos); ok = d >= lo && d <= hi; }
        miss += !ok;
    }
    if (miss >= n) trial_stop = 1;
}

// ---- LOCK_TRIAL_TREE=<slice> (with LOCK_TRIAL_WARPS=1): trials that share the beginning of their warp lists share
// that part of the run. The lines are all read first and sorted by warp list. Each slice of <slice> trials (default
// 256) is one forked child, as a plain trial is; in it the game runs once to the first update at which the slice's
// lists differ, then a child is forked for each group of lists that go on the same way (one after the other; the last
// group goes on in the same process), and so on down to single trials, which run to the end and write the usual
// line. Every trial still sees every update of the game from the fork at LOCK_TRIAL_AT, so the lines are the same as
// without the tree ("ms" is the time since the slice began). LOCK_TRIAL_SECONDS is per stretch between two forks.
// A child that ends badly gets one line {"name": the first of its trials, "fail": status, "lost": how many it had}.
// Not in this mode: LOCK_TRIAL_TRACE, LOCK_TRIAL_RESTORE, and the "@k" and "~mask" name suffixes.
typedef struct { char name[64]; TWarp *w; int n; } TTrial;
static TTrial *tt; static int ntt;
static Cpu tree_save;
static int twarp_cmp(const TWarp *a, const TWarp *b) {
    if (a->at != b->at) return a->at < b->at ? -1 : 1;
    if (a->x != b->x) return a->x < b->x ? -1 : 1;
    if (a->y != b->y) return a->y < b->y ? -1 : 1;
    if (a->jump != b->jump) return a->jump - b->jump;
    if (a->pk != b->pk) return a->pk - b->pk;
    if (a->pprof != b->pprof) return a->pprof - b->pprof;
    if (a->poff != b->poff) return a->poff - b->poff;
    if (a->pser != b->pser) return a->pser < b->pser ? -1 : 1;
    if (a->pval != b->pval) return a->pval < b->pval ? -1 : 1;
    return 0;
}
static int ttrial_cmp(const void *pa, const void *pb) {
    const TTrial *a = &tt[*(const int *)pa], *b = &tt[*(const int *)pb];
    for (int i = 0; i < a->n && i < b->n; i++) { int d = twarp_cmp(&a->w[i], &b->w[i]); if (d) return d; }
    if (a->n != b->n) return a->n - b->n;
    return *(const int *)pa - *(const int *)pb;
}
static int tree_same(const TTrial *a, const TTrial *b, int i) {      // the same entry i (or neither has one)
    if (a->n <= i || b->n <= i) return a->n <= i && b->n <= i;
    return !twarp_cmp(&a->w[i], &b->w[i]);
}
static void tree_use(const TTrial *t) {
    nwarps = t->n;
    for (int i = 0; i < t->n; i++) warps[i] = t->w[i];
}
static void tree_step(Cpu *c, uint64_t target, long until) {         // the trial's updates up to pad-script position until
    extern void guest_call_orig(Cpu *, uint64_t); extern void guest_call(Cpu *, uint64_t);
    while (trial_pos < until && !trial_stop) {
        warps_apply(g_player, trial_pos);
        for (int w = 0; w < nwarps; w++) if (warps[w].jump && warps[w].at == trial_pos) {   // (see warps_parse)
            *c = tree_save; c->x[0] = g_player; c->x[1] = 3; c->x[2] = 0; guest_call(c, g_modules[0].base + 0x15e3fb0);
        }
        *c = tree_save; guest_call_orig(c, target); trial_pos++;
        cross_step(g_player, trial_pos); snap_step(g_player, trial_pos); fields_step(g_player, trial_pos);
        stop_check();
    }
}
static pid_t tree_fork(void) {
    extern pthread_mutex_t g_klock; extern void lock_audio_fork(int), lock_heaps_fork(int);
    fflush(NULL);
    lock_audio_fork(1); lock_heaps_fork(1); pthread_mutex_lock(&g_klock);
    pid_t pid = fork();
    pthread_mutex_unlock(&g_klock); lock_heaps_fork(0); lock_audio_fork(0);
    return pid;
}
static void tree_fail(int ofd, const char *name, int st, int lost) {
    char b[200]; int l = snprintf(b, sizeof b, "{\"name\": \"%s\", \"die\": [], \"fail\": %d, \"lost\": %d}\n", name, st, lost);
    if (write(ofd, b, l) != l) {}
}
static void tree_run(Cpu *c, uint64_t target, int *ix, int n, long end, int ofd, double t0, unsigned secs) {
    for (;;) {
        const TTrial *a = &tt[ix[0]], *b = &tt[ix[n - 1]];
        int i = 0; while (i < a->n && i < b->n && !twarp_cmp(&a->w[i], &b->w[i])) i++;      // sorted: the whole group shares i entries
        if (n == 1 || (i == a->n && i == b->n) || trial_stop) {      // one trial (or one list under several names): to the end
            tree_use(a); alarm(secs); tree_step(c, target, end); alarm(0);
            for (int k = 0; k < n; k++) trial_line(tt[ix[k]].name, "", "", t0, 1, ofd);
            return;
        }
        int first = 0; while (tt[ix[first]].n <= i) first++;          // (a list that ends here sorts first and has no entry i)
        tree_use(b); alarm(secs); tree_step(c, target, tt[ix[first]].w[i].at); alarm(0);
        int g0 = 0;
        for (;;) {
            int g1 = g0 + 1;
            while (g1 < n && tree_same(&tt[ix[g0]], &tt[ix[g1]], i)) g1++;
            if (g1 == n) { ix += g0; n -= g0; break; }                // the last group goes on in this process
            pid_t pid = tree_fork();
            if (pid < 0) FATAL("[lock] trials: fork failed\n");
            if (!pid) { tree_run(c, target, ix + g0, g1 - g0, end, ofd, t0, secs); _exit(0); }
            int st = 0; while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
            if (!WIFEXITED(st) || WEXITSTATUS(st)) tree_fail(ofd, tt[ix[g0]].name, st, g1 - g0);
            g0 = g1;
        }
    }
}

void lock_tick(Cpu *c, uint64_t target) {
    extern void guest_call_orig(Cpu *, uint64_t);
    extern void guest_call(Cpu *, uint64_t);
    const char *path = ENV("LOCK_TRIALS");
    static int done; static long at = -1, ticks;
    if (!path || done || !padscript_active() || !g_player) { guest_call_orig(c, target); return; }
    if (at < 0) { const char *e = ENV("LOCK_TRIAL_AT"); at = e ? atol(e) : 2196; e = ENV("LOCK_TRIAL_TICKS"); ticks = e ? atol(e) : 2750; }
    if (padscript_pos() != at) { guest_call_orig(c, target); return; }
    done = 1;
    FILE *in = fopen(path, "r"), *out = fopen(ENV("LOCK_TRIALS_OUT") ? ENV("LOCK_TRIALS_OUT") : "trials.jsonl", "a");   // (appended: O_APPEND)
    if (!in || !out) FATAL("[lock] trials: cannot open %s or the output\n", path);
    static Cpu save; save = *c;
    // Each trial runs in a forked child: a private copy of the whole process at this frame, with only this thread in
    // it, so nothing has to be put back and LOCK_TRIAL_JOBS of them (default 1) run side by side. (Putting memory back
    // in one process instead crashed the game's other threads.) LOCK_TRIAL_RESTORE=1 keeps the one-process way.
    int restore = ENV("LOCK_TRIAL_RESTORE") != NULL, jobs = ENV("LOCK_TRIAL_JOBS") ? atoi(ENV("LOCK_TRIAL_JOBS")) : 1, live = 0;
    if (restore) snapshot_take();
    for (const char *t = ENV("LOCK_TRIAL_TILES"); t && *t && ntiles < 64; ) {
        if (sscanf(t, "%d,%d", &tiles[ntiles][0], &tiles[ntiles][1]) == 2) ntiles++;
        t = strchr(t, ' '); if (t) t++;
    }
    int ofd = fileno(out);
    char name[64], sm[64] = "", pm[64] = ""; int n = 0; double t00 = now_ms();
    // LOCK_TRIAL_WARPS=1: each line is "name list" instead, the list as LOCK_WARPS ("-" for none), applied in the
    // trial before the update with that pad-script position; no items are moved (RRB-LMG-Q4G: a code as places to stand).
    // The pad stands still in a trial: fork where the script has no button down.
    int wmode = ENV("LOCK_TRIAL_WARPS") != NULL; static char wl[16384];
    static struct { pid_t pid; char name[64]; } kid[64];   // a child that ends badly gets a line too: {"name", "fail": wait status}
#define REAP() do { int st; pid_t w = wait(&st); if (w > 0) { live--; for (int i = 0; i < 64; i++) if (kid[i].pid == w) { kid[i].pid = 0; \
        if (!WIFEXITED(st) || WEXITSTATUS(st)) { char b[160]; int l = snprintf(b, sizeof b, "{\"name\": \"%s\", \"die\": [], \"fail\": %d}\n", kid[i].name, st); \
            if (write(ofd, b, l) != l) {} } } } else live = 0; } while (0)
    LOG("[lock] trials: starting (%s, %d at a time, %ld ticks each)\n", restore ? "one process" : "forked", jobs, ticks);
    if (wmode && ENV("LOCK_TRIAL_TREE")) {
        int slice = atoi(ENV("LOCK_TRIAL_TREE")), cap = 0; if (slice < 1) slice = 256;
        unsigned secs = ENV("LOCK_TRIAL_SECONDS") ? (unsigned)atoi(ENV("LOCK_TRIAL_SECONDS")) : 120;
        while (fscanf(in, "%63s %16383s", name, wl) == 2) {
            if (ntt == cap) { cap = cap ? cap * 2 : 1024; tt = realloc(tt, (size_t)cap * sizeof *tt); if (!tt) FATAL("[lock] trials: no memory\n"); }
            if ((nwarps = warps_parse(strcmp(wl, "-") ? wl : "")) < 0) FATAL("[lock] trials: %s: bad warp list\n", name);
            TTrial *t = &tt[ntt++]; snprintf(t->name, sizeof t->name, "%s", name); t->n = nwarps;
            t->w = malloc((size_t)(nwarps ? nwarps : 1) * sizeof *t->w); if (!t->w) FATAL("[lock] trials: no memory\n");
            for (int i = 0; i < nwarps; i++) t->w[i] = warps[i];
            for (int i = 1; i < nwarps; i++) for (int j = i; j > 0 && t->w[j].at < t->w[j - 1].at; j--) { TWarp x = t->w[j]; t->w[j] = t->w[j - 1]; t->w[j - 1] = x; }
        }
        int *ix = malloc((size_t)(ntt ? ntt : 1) * sizeof *ix); for (int i = 0; i < ntt; i++) ix[i] = i;
        qsort(ix, (size_t)ntt, sizeof *ix, ttrial_cmp);
        static struct { pid_t pid; int first, n; } sk[64];
        for (int s0 = 0; s0 < ntt || live > 0; ) {
            while (live > 0 && (live >= jobs || s0 >= ntt)) {
                int st; pid_t w = wait(&st);
                if (w <= 0) { live = 0; break; }
                for (int i = 0; i < 64; i++) if (sk[i].pid == w) { sk[i].pid = 0; live--; if (!WIFEXITED(st) || WEXITSTATUS(st)) tree_fail(ofd, tt[sk[i].first].name, st, sk[i].n); }
            }
            if (s0 >= ntt) continue;
            int sn = ntt - s0 < slice ? ntt - s0 : slice;
            pid_t pid = tree_fork();
            if (pid < 0) FATAL("[lock] trials: fork failed\n");
            if (pid > 0) { live++; for (int i = 0; i < 64; i++) if (!sk[i].pid) { sk[i].pid = pid; sk[i].first = ix[s0]; sk[i].n = sn; break; } s0 += sn; continue; }
            lock_trial_child = 1; tree_save = save;
            cross_setup(); snap_setup(); fields_setup(); ntdie = 0; trial_stop = 0; trial_pos = at; prof_setup(""); lock_trial_active = 1;
            tree_run(c, target, ix + s0, sn, at + ticks, ofd, now_ms(), secs);
            _exit(0);
        }
        LOG("[lock] trials: %d done in %.1f s (tree, slices of %d)\n", ntt, (now_ms() - t00) / 1e3, slice);
        _exit(0);
    }
    while (wmode ? fscanf(in, "%63s %16383s", name, wl) == 2 : fscanf(in, "%63s %63s %63s", name, sm, pm) == 3) {
        if (!wmode && (strlen(sm) != 19 || strlen(pm) != 19)) FATAL("[lock] trials: %s: masks are 19 characters\n", name);
        n++;
        if (!restore) {
            while (live >= jobs) REAP();
            fflush(NULL);
            // (the runtime's kernel, audio and heap locks are taken across the fork, so no other thread holds one in
            // the child's copy: a child forked while one did hung at its first call that needs it)
            extern pthread_mutex_t g_klock; extern void lock_audio_fork(int), lock_heaps_fork(int);   // (apply.sh adds the two)
            lock_audio_fork(1); lock_heaps_fork(1); pthread_mutex_lock(&g_klock);
            pid_t pid = fork();
            pthread_mutex_unlock(&g_klock); lock_heaps_fork(0); lock_audio_fork(0);
            if (pid < 0) FATAL("[lock] trials: fork failed\n");
            if (pid > 0) { live++; for (int i = 0; i < 64; i++) if (!kid[i].pid) { kid[i].pid = pid; snprintf(kid[i].name, 64, "%s", name); break; } continue; }
            lock_trial_child = 1;
        } else { snapshot_restore(); *c = save; }
        double t0 = now_ms();
        if (!restore) alarm(ENV("LOCK_TRIAL_SECONDS") ? (unsigned)atoi(ENV("LOCK_TRIAL_SECONDS")) : 120);   // (a child that waits for a thread it does not have)
        if (!wmode) trial_items(sm, pm);
        else if ((nwarps = warps_parse(strcmp(wl, "-") ? wl : "")) < 0) FATAL("[lock] trials: %s: bad warp list\n", name);
        cross_setup(); snap_setup(); fields_setup();
        {   // "name@k": the gameplay random generator (sead::Random at LOCK_TRIAL_RNG, default the address seen for this
            // course's sub-area, 0x72db546cf8) is stepped k times first, to see whether a result depends on it
            const char *sk = strchr(name, '@'); int k = sk ? atoi(sk + 1) : 0;
            uint64_t g = ENV("LOCK_TRIAL_RNG") ? strtoull(ENV("LOCK_TRIAL_RNG"), NULL, 16) : 0x72db546cf8ull;
            uint32_t *r = (uint32_t *)(uintptr_t)g;
            for (int i = 0; i < k && heap_ptr(g & ~7ull); i++) { uint32_t t = r[0] ^ (r[0] << 11); r[0] = r[1]; r[1] = r[2]; r[2] = r[3]; r[3] = r[3] ^ (r[3] >> 19) ^ t ^ (t >> 8); }
        }
        ntdie = 0; trial_stop = 0; trial_pos = at; prof_setup(name); lock_trial_active = 1;
        FILE *tf = NULL;   // LOCK_TRIAL_TRACE=<folder>: every live actor after every update of each trial, in <folder>/<name>.live
        if (ENV("LOCK_TRIAL_TRACE")) { char tp[512]; snprintf(tp, sizeof tp, "%s/%s.live", ENV("LOCK_TRIAL_TRACE"), name); tf = fopen(tp, "wb"); live_ids_once(); }
        // LOCK_TRIAL_DUMP=<profile ids>: with LOCK_TRIAL_TRACE, also <folder>/<name>.mem: after every update, for each live
        // actor of those profiles, {i64 update, u64 guest address, u32 serial, u16 profile, u16 n} and its first n bytes
        // (LOCK_TRIAL_DUMP_LEN, default 0x800), from LOCK_TRIAL_DUMP_FROM to LOCK_TRIAL_DUMP_TO (updates; default all);
        // LOCK_TRIAL_DUMP_LIST as LOCK_MEM_LIST (mem_dump)
        FILE *mf = NULL; MemSel dsel; long dump_from = 0, dump_to = 1L << 40;
        if (tf && ENV("LOCK_TRIAL_DUMP")) {
            char tp[512]; snprintf(tp, sizeof tp, "%s/%s.mem", ENV("LOCK_TRIAL_TRACE"), name); mf = fopen(tp, "wb");
            mem_sel(&dsel, ENV("LOCK_TRIAL_DUMP"), ENV("LOCK_TRIAL_DUMP_LEN"), ENV("LOCK_TRIAL_DUMP_LIST"));
            if (ENV("LOCK_TRIAL_DUMP_FROM")) dump_from = atol(ENV("LOCK_TRIAL_DUMP_FROM"));
            if (ENV("LOCK_TRIAL_DUMP_TO")) dump_to = atol(ENV("LOCK_TRIAL_DUMP_TO"));
            if (mf) setvbuf(mf, NULL, _IOFBF, 1 << 22);
        }
        for (long k = 0; k < ticks && !trial_stop; k++) {
            if (wmode) {
                warps_apply(g_player, trial_pos);
                for (int w = 0; w < nwarps; w++) if (warps[w].jump && warps[w].at == trial_pos) {   // (see warps_parse)
                    *c = save; c->x[0] = g_player; c->x[1] = 3; c->x[2] = 0; guest_call(c, g_modules[0].base + 0x15e3fb0);
                }
            }
            *c = save; guest_call_orig(c, target); trial_pos++;
            cross_step(g_player, trial_pos); snap_step(g_player, trial_pos); fields_step(g_player, trial_pos);
            if (wmode) stop_check();
            if (tf) live_dump(tf, g_player, trial_pos);
            if (ENV("LOCK_TRIAL_HEAPDUMP") && trial_pos == (ENV("LOCK_TRIAL_HEAPDUMP_AT") ? atol(ENV("LOCK_TRIAL_HEAPDUMP_AT")) : at + ticks)) heap_dump(ENV("LOCK_TRIAL_HEAPDUMP"));
            if (mf && trial_pos >= dump_from && trial_pos <= dump_to) mem_dump(mf, g_player, trial_pos, &dsel);
        }
        if (tf) fclose(tf);
        if (mf) fclose(mf);
        lock_trial_active = 0;
        if (prof_fn > -3 && ENV("LARECOMP_FNPROF")) { fnprof_frame(9000000); g_fnprof = 0; fnprof_frame(9000001); }
        trial_line(name, sm, pm, t0, wmode, ofd);
        if (!restore) _exit(0);
    }
    while (live > 0) REAP();
    LOG("[lock] trials: %d done in %.1f s\n", n, (now_ms() - t00) / 1e3);
    _exit(0);
}

// LOCK_CAP_OUT=<file> (text): the area's counts of live actors by category, and every call of the spawn check.
// The game counts an area's live actors by category in a table (an actor's +0x48 -> +0x140 -> +0x70; the count of category
// k is the u32 at +8 + 4 k), and a spawner (a blaster, a pipe, a block's contents) is refused while the category of what
// it makes is at its cap (main+0x23c986c: 1, 100, 100, 100, 50, 100 for categories 4 to 9; a profile of kind 1 or 3 is
// category 5, of kind 2 category 6, unless its flags say otherwise). The check is main+0xd88890 (x0 the spawner's
// record block: +0 its owner, +8 a mode, +0x10 the record: +4 most live at once, +8 most ever, +0xc flags, +0x10 made
// so far, +0x28 live now; w1 a side). Lines:
//   C <update> <12 counts, categories 0 to 11>      after a player update on which a count has changed
//   T <update> <the caller's return address, main+hex> <owner serial> <owner profile> <owner x> <y> <mode> <w1>
//     <flags, hex> <most live> <most ever> <made> <live> <category 5's count> <answer: 1 refused>     one per call
// LOCK_CAP_ADD="<update>:<category>:<n>": n is added to a category's count once, before that update (a test of what a
// count at its cap does).
// LOCK_RNG_KICK="<update>:<n>": the area's sead::Random (+0x140 -> +0x100, +8: the gameplay generator) is advanced n
// draws once, before that update: whether the generator's values reach a lock's machine.
static FILE *cap_out; static int cap_tried;
static FILE *cap_file(void) {
    if (!cap_tried) { cap_tried = 1; const char *p = ENV("LOCK_CAP_OUT"); if (p && !(cap_out = fopen(p, "w"))) FATAL("[lock] %s: cannot create\n", p); }
    return cap_out;
}
static uint64_t cap_table(uint64_t actor) {
    uint64_t area = heap_ptr(actor) ? rd64(actor + 0x48) : 0, w = heap_ptr(area) ? rd64(area + 0x140) : 0, t = heap_ptr(w) ? rd64(w + 0x70) : 0;
    return heap_ptr(t) ? t : 0;
}
static _Thread_local uint64_t cap_self, cap_lr; static _Thread_local uint32_t cap_w1;
void lock_cap_in(Cpu *c) { cap_self = c->x[0]; cap_w1 = (uint32_t)c->x[1]; cap_lr = c->x[30]; }
void lock_cap_out(Cpu *c) {
    FILE *f = cap_file();
    if (!f) return;
    uint64_t self = cap_self, owner = heap_ptr(self) ? rd64(self) : 0, st = heap_ptr(self) ? rd64(self + 0x10) : 0, t = cap_table(owner);
    float xy[2] = {0, 0}; int prof = -1; uint32_t serial = 0, r[5] = {0};
    if (heap_ptr(owner)) { memcpy(xy, (void *)(uintptr_t)(owner + 0x230), 8); prof = actor_profile(owner); serial = rd32(owner + 0x30); }
    if (heap_ptr(st)) { r[0] = rd32(st + 0xc); r[1] = rd32(st + 4); r[2] = rd32(st + 8); r[3] = rd32(st + 0x10); r[4] = rd32(st + 0x28); }
    char line[256];
    snprintf(line, sizeof line, "T %lld main+%#llx %u %d %.3f %.3f %u %d %x %u %u %u %u %d %d\n",
             (long long)(lock_trial_active ? trial_pos : padscript_active() ? padscript_pos() : -1), (unsigned long long)(cap_lr - MAIN_BASE),
             serial, prof, xy[0], xy[1], heap_ptr(self) ? rd32(self + 8) : 0, (int)cap_w1, r[0], r[1], r[2], r[3], r[4],
             t ? (int)rd32(t + 8 + 4 * 5) : -1, (int)(c->x[0] & 1));
    fputs(line, f);
}
static void cap_record(uint64_t player) {
    int64_t pos = padscript_pos();
    {   const char *e = ENV("LOCK_CAP_ADD"); static long at = -2; static int cat, n;
        if (e && at == -2 && sscanf(e, "%ld:%d:%d", &at, &cat, &n) != 3) FATAL("[lock] LOCK_CAP_ADD=update:category:n\n");
        uint64_t t = e && pos == at ? cap_table(player) : 0;
        if (t && cat >= 0 && cat < 12) { *(volatile uint32_t *)(uintptr_t)(t + 8 + 4 * cat) += (uint32_t)n; LOG("[lock] LOCK_CAP_ADD: category %d %+d at %ld\n", cat, n, at); }
    }
    {   const char *e = ENV("LOCK_RNG_KICK"); static long at = -2; static int n;
        if (e && at == -2 && sscanf(e, "%ld:%d", &at, &n) != 2) FATAL("[lock] LOCK_RNG_KICK=update:n\n");
        if (e && pos == at) {
            uint64_t area = rd64(player + 0x48), w = heap_ptr(area) ? rd64(area + 0x140) : 0, g = heap_ptr(w) ? rd64(w + 0x100) : 0;
            if (!heap_ptr(g)) LOG("[lock] LOCK_RNG_KICK: no generator\n");
            else {
                volatile uint32_t *s = (volatile uint32_t *)(uintptr_t)(g + 8);
                LOG("[lock] LOCK_RNG_KICK: generator %#llx, state %08x %08x %08x %08x, %d draws at %ld\n", (unsigned long long)(g + 8), s[0], s[1], s[2], s[3], n, at);
                for (int i = 0; i < n; i++) { uint32_t x = s[0] ^ (s[0] << 11); s[0] = s[1]; s[1] = s[2]; s[2] = s[3]; s[3] = s[3] ^ (s[3] >> 19) ^ x ^ (x >> 8); }
            }
        }
    }
    FILE *f = cap_file(); uint64_t t = f ? cap_table(player) : 0;
    if (!t) return;
    static uint32_t last[12]; uint32_t now[12]; memcpy(now, (void *)(uintptr_t)(t + 8), sizeof now);
    if (memcmp(now, last, sizeof now)) {
        memcpy(last, now, sizeof now);
        char line[256]; int k = snprintf(line, sizeof line, "C %lld", (long long)pos);
        for (int i = 0; i < 12; i++) k += snprintf(line + k, sizeof line - (size_t)k, " %u", now[i]);
        line[k++] = '\n'; line[k] = 0; fputs(line, f);
    }
    if (pos % 64 == 0) fflush(f);   // (the trace's exit is _exit)
}

void lock_player_frame(Cpu *c, uint64_t player) {
    g_player = player;
    seen_player = 1;
    {
        static FILE *kl; static long n; static int tried;
        const char *kp = ENV("LOCK_KEYLOG");
        if (kp && !kl && !tried) { tried = 1; kl = fopen(kp, "w"); }
        if (kl) {
            int32_t sx, sy; lock_left_stick(&sx, &sy);   // left stick, -32767..32767, up positive
            fprintf(kl, "%ld %llx %.3f %.3f %d %d\n", n++, (unsigned long long)input_player_buttons(),
                    *(float *)(uintptr_t)(player + 0x230), *(float *)(uintptr_t)(player + 0x234), sx, sy);
            if (n % 30 == 0) fflush(kl);
        }
    }
    if (padscript_active()) { act_record(player); live_record(player); mem_record(player); scan_step(); cap_record(player); }
    {   // LOCK_BT=<update>: the guest call chain of the player's update on that update (return addresses as main+offsets)
        const char *bt = ENV("LOCK_BT");
        if (bt && padscript_active() && padscript_pos() == atol(bt)) {
            uint64_t fp = c->x[29]; LOG("[lock] bt: lr main+%#llx\n", (unsigned long long)(c->x[30] - MAIN_BASE));
            for (int i = 0; i < 40 && fp > 0x1000 && !(fp & 7); i++) {
                uint64_t nfp = rd64(fp), lr = rd64(fp + 8);
                LOG("[lock] bt: %2d main+%#llx (fp %#llx)\n", i, (unsigned long long)(lr - MAIN_BASE), (unsigned long long)fp);
                if (nfp <= fp) break;
                fp = nfp;
            }
        }
    }
    {   // LOCK_WARPS="N:x:y,N:x:y,...": a list of warps (above)
        const char *ws = ENV("LOCK_WARPS"); static int parsed;
        if (ws && padscript_active()) {
            if (!parsed) { parsed = 1; if ((nwarps = warps_parse(ws)) < 0) FATAL("[lock] LOCK_WARPS=N:x:y,N:x:y,...\n"); LOG("[lock] LOCK_WARPS: %d warps\n", nwarps); }
            warps_apply(player, (long)padscript_pos());
        }
    }
    const char *w = ENV("LOCK_WARP");
    if (!w || !padscript_active()) return;
    static long at = -1; static float x, y;
    if (at < 0) { if (sscanf(w, "%ld:%f:%f", &at, &x, &y) != 3) FATAL("[lock] LOCK_WARP=N:x:y\n"); }
    if (padscript_pos() != at) return;
    static const int xo[] = {0x230, 0x304, 0x310};
    for (int i = 0; i < 3; i++) {
        *(float *)(uintptr_t)(player + xo[i]) = x;
        *(float *)(uintptr_t)(player + xo[i] + 4) = y;
    }
    LOG("[lock] warped player %llx to %.1f, %.1f at update %ld\n", (unsigned long long)player, x, y, at);
}
