// CPU-side analysis for the duck-only GPU search: replays inputs with the full model (lockmodel.h, the bit-exact port
// of locksim.c) and walk()'s bookkeeping, and reports what the time-to-solution estimate needs.
// Build (Mac): c++ -std=c++17 -O2 -ffp-contract=off -o analyze analyze.cpp
//   analyze draws <update> ...     one input: every final pick, who survives and why, and the 16 neighbours that differ
//                                  only at bounces 156..159
//   analyze states <file> ...      states_<tag>.bin written by `lockgpu run tag=<tag>`: failures carried, picks to come,
//                                  hit rate by pick order, where the first final pick starts
// Parameters are those of the island runs (killext=1 tgt=8091 rho=0.0102 auth=20 smin=-3.4 nzpen=1.5 w16=1 nw=32).
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <map>
#include <string>
#include "lockcompact.h"

static uint32_t R[NSTREAM];
static Params P;
enum { PRUNE_T = 9503 };
struct DumpRec { CState c; uint8_t stage, ka, ks, ke; };

struct Pick { int order, t, actor, ku, idx, rej, col, row, hit, hit_strict; };
struct Rep {
    Lock s; unsigned miss = 0, badm = 0, picked = 0; std::vector<Pick> picks; int lastpick[16]; int dropped_at = 0;
    int maxbad = 0, maxbad_t = 0;       // most Magikoopas below SMIN at one time since update 9503, and when first reached
    unsigned everbad = 0;
    const char *why[16];
};

// Runs the input (bit k of hist: bounce k draws) to update `until`, keeping walk()'s masks from update 9503 on.
static void replay(const uint32_t *hist, int until, Rep &r) {
    lock_init(&r.s, R);
    for (int i = 0; i < 16; i++) { r.lastpick[i] = -1; r.why[i] = ""; }
    Lock &s = r.s; int kb = 0, pruning = 0;
    for (;;) {
        int t = next_event(&s);
        int lim = t < until ? t : until - 1;
        while (kb < NBITS && BOUNCE0 + BOUNCE_DT * kb <= lim) { if (hist[kb >> 5] >> (kb & 31) & 1) s.n++; kb++; }
        if (!pruning && t >= PRUNE_T) {     // the state at update 9503, before anything on it: every Magikoopa below SMIN starts as "bad"
            pruning = 1;
            for (int i = 0; i < 16; i++) { AV v = view_of(&s.m[i], &P); if (score1x(&v, 0, &P) < P.SMIN) r.badm |= 1u << i; }
            r.maxbad = popc16(r.badm); r.maxbad_t = PRUNE_T; r.everbad = r.badm;
        }
        if (t >= until) { s.t = until; break; }
        unsigned stepped = 0;
        s.t = t;
        if (t >= PERIODIC0 && (t - PERIODIC0) % PERIODIC_DT == 0) s.n += 3;
        for (int i = 15; i >= 0; i--) {
            Kameck *a = &s.m[i];
            if (a->next != t) continue;
            int ph = a->phase, ku = a->k;
            step_actor(&s, a, R);
            stepped |= 1u << i;
            if (!pruning) continue;
            AV v = view_of(a, &P);
            if (ph == PREPICK) {
                if (t > 10021) { r.miss |= 1u << i; r.why[i] = "its pick came too late (after update 10021)"; }
                else if (t >= 9846) {
                    Pick p; p.order = (int)r.picks.size(); p.t = t; p.actor = i; p.ku = ku; p.idx = s.n - 4; p.rej = v.rej; p.col = p.row = -1; p.hit = p.hit_strict = 0;
                    if (!v.rej) {
                        Kameck q = *a; land(&q); p.col = (int)(q.x / 16.0f); p.row = (int)(q.y / 16.0f + 0.5f);
                        p.hit = kill_pos(q.x, q.y, &P); p.hit_strict = strict_pos(q.x, q.y, &P);
                        r.picked |= 1u << i; r.lastpick[i] = (int)r.picks.size();
                        if (!p.hit) { r.miss |= 1u << i; r.why[i] = "its final pick missed"; }
                    }
                    r.picks.push_back(p);
                }
            } else if (ph == TELE && a->phase == ATTACK && t >= 9915) {
                if (!v.bob || t > 10090) { r.miss |= 1u << i; r.why[i] = t > 10090 ? "it landed too late to be visible" : "it landed outside a kill position after a re-pick or early pick"; }
            }
        }
        s.t = t + 1;
        if (pruning && stepped) for (int i = 0; i < 16; i++) if (stepped >> i & 1) {
            AV v = view_of(&s.m[i], &P);
            if (score1x(&v, 0, &P) < P.SMIN) r.badm |= 1u << i; else r.badm &= ~(1u << i);
        }
        if (pruning) { r.everbad |= r.badm; if (popc16(r.badm) > r.maxbad) { r.maxbad = popc16(r.badm); r.maxbad_t = t; } }
        if (pruning && !r.dropped_at && (popc16(r.miss) > 1 || popc16(r.badm) > 1)) r.dropped_at = t;
    }
}
static int kills(const Lock *s, int ext) { int k = 0; for (int i = 0; i < 16; i++) k += kill_cell_rule(&s->m[i], ext, &P); return k; }
static const char *PH[] = {"shot", "post-shot", "pre-pick", "hide", "teleport", "attack-wait"};

static void cmd_draws(int argc, char **argv) {
    uint32_t hist[5] = {0};
    for (int i = 2; i < argc; i++) { int u = atoi(argv[i]); if (u < BOUNCE0 || (u - BOUNCE0) % BOUNCE_DT) { fprintf(stderr, "%d is not a bounce update\n", u); exit(2); } int k = (u - BOUNCE0) / BOUNCE_DT; hist[k >> 5] |= 1u << (k & 31); }
    Rep r; replay(hist, EVENT, r);
    printf("kills at update %d: extended rule %d, strict rule %d\n", EVENT, kills(&r.s, 1), kills(&r.s, 0));
    printf("final picks in time order (order, update, Magikoopa, counter k, stream index, target cell, result):\n");
    int hits = 0, n = 0;
    for (const Pick &p : r.picks) {
        if (p.rej) printf("  -   %5d  m%-2d k=%d  index %d  left of the grid: it re-picks when it teleports\n", p.t, p.actor, p.ku, p.idx);
        else { n++; hits += p.hit; printf("  %-3d %5d  m%-2d k=%d  index %d  cell (%d,%d)  %s%s\n", n, p.t, p.actor, p.ku, p.idx, p.col, p.row, p.hit ? "HIT" : "miss", p.hit && !p.hit_strict ? " (extended rule only)" : ""); }
    }
    printf("  %d of %d final picks hit; first final pick starts at stream index %d\n", hits, n, r.picks.empty() ? 0 : r.picks[0].idx);
    printf("most Magikoopas below SMIN at one time from update 9503 on: %d (first at update %d); ever below SMIN:", r.maxbad, r.maxbad_t);
    for (int i = 0; i < 16; i++) if (r.everbad >> i & 1) printf(" m%d", i); printf("\n");
    printf("Magikoopas that do not die:\n");
    for (int i = 0; i < 16; i++) {
        const Kameck *a = &r.s.m[i];
        if (kill_cell_rule(a, 1, &P)) continue;
        int vis = a->phase == SHOT || a->phase == POST || a->phase == PREPICK;
        printf("  m%-2d phase %s, cell (%d,%d), visible since %d: ", i, PH[a->phase], (int)(a->x / 16.0f), (int)(a->y / 16.0f + 0.5f), a->enter);
        if (!vis) printf("hidden at the event");
        else if (a->enter > EVENT - 5) printf("became visible too late");
        else if (a->phase == PREPICK && a->next <= EVENT) printf("its pick (the start of its vanish) is due on the event update itself");
        else printf("visible but not in a kill position");
        if (r.lastpick[i] >= 0) { const Pick &p = r.picks[r.lastpick[i]]; printf("; its final pick: update %d, k=%d, cell (%d,%d), %s", p.t, p.ku, p.col, p.row, p.hit ? "hit" : "miss"); }
        else printf("; no final pick in 9846..10021");
        if (r.badm >> i & 1) printf("; off the k = 0 track or its timing (below SMIN)");
        if (*r.why[i]) printf("; %s", r.why[i]);
        printf("\n");
    }
    printf("neighbours (bounces 156..159 set to every pattern, 1 = draw), kills under the extended rule and who survives:\n");
    for (int m = 0; m < 16; m++) {
        uint32_t h2[5]; memcpy(h2, hist, sizeof h2);
        for (int b = 0; b < 4; b++) { int k = 156 + b; if (m >> b & 1) h2[k >> 5] |= 1u << (k & 31); else h2[k >> 5] &= ~(1u << (k & 31)); }
        Rep q; replay(h2, EVENT, q);
        printf("  %d%d%d%d: %2d kills%s; survivors:", m & 1, m >> 1 & 1, m >> 2 & 1, m >> 3 & 1, kills(&q.s, 1), !memcmp(h2, hist, sizeof h2) ? " (this input)" : "");
        for (int i = 0; i < 16; i++) if (!kill_cell_rule(&q.s.m[i], 1, &P)) printf(" m%d", i);
        printf("\n");
    }
}

static void cmd_states(int argc, char **argv) {
    struct Agg { double n = 0; double fail[8] = {0}, missh[8] = {0}, badh[8] = {0}, pend[18] = {0}, joint[4][18] = {{0}}, ordh[17][2] = {{0}}; std::map<int, double> first; };
    std::map<int, Agg> all, norm;       // by stage; norm: what the normal rule (two failures allowed) keeps
    long recs = 0, bad = 0; unsigned long long ev[17] = {0}, evbad[17][8] = {{0}}, evbadt[17][8] = {{0}}; double evord[17][17][2] = {{{0}}}; std::map<int, double> evfirst[17];
    for (int fi = 2; fi < argc; fi++) {
        FILE *f = fopen(argv[fi], "rb"); if (!f) { perror(argv[fi]); exit(1); }
        DumpRec d;
        while (fread(&d, sizeof d, 1, f) == 1) {
            recs++;
            int until = d.stage >= 160 ? EVENT : BOUNCE0 + BOUNCE_DT * (d.stage + 1); if (until > EVENT) until = EVENT;
            Rep r; replay(d.c.hist, until, r);
            if (r.miss != d.c.miss || r.badm != d.c.badm || (uint16_t)r.s.n != d.c.n) bad++;
            if (d.stage >= 160) {
                int kk = kills(&r.s, 1); ev[kk]++; if (kk != d.ka) bad++;
                evbad[kk][r.maxbad > 7 ? 7 : r.maxbad]++;
                int tb = r.maxbad_t <= PRUNE_T ? 0 : r.maxbad_t < 9683 ? 1 : r.maxbad_t < 9863 ? 2 : 3; if (r.maxbad > 2) evbadt[kk][tb]++;
                int ord = 0; for (const Pick &p : r.picks) if (!p.rej) { if (ord < 17) evord[kk][ord][p.hit]++; ord++; }
                if (!r.picks.empty()) evfirst[kk][r.picks[0].idx]++;
            }
            double w = d.stage == 155 ? 64.0 : 1.0;      // 1 in 64 of the states past bounce 155 are dumped
            int nm = popc16(r.miss), nb = popc16(r.badm), nf = popc16(r.miss | r.badm);
            int pending = 0; for (int i = 0; i < 16; i++) if (!(r.picked >> i & 1) && !((r.miss | r.badm) >> i & 1)) pending++;
            for (int pass = 0; pass < 2; pass++) {
                if (pass == 1 && (nm > 2 || nb > 2)) continue;
                Agg &a = (pass ? norm : all)[d.stage];
                a.n += w; a.fail[nf > 7 ? 7 : nf] += w; a.missh[nm > 7 ? 7 : nm] += w; a.badh[nb > 7 ? 7 : nb] += w; a.pend[pending] += w;
                if (nf < 4) a.joint[nf][pending] += w;
                int ord = 0; for (const Pick &p : r.picks) if (!p.rej) { if (ord < 17) a.ordh[ord][p.hit] += w; ord++; }
                if (!r.picks.empty()) a.first[r.picks[0].idx] += w;
            }
        }
        fclose(f);
    }
    printf("%ld records replayed; %ld disagree with the GPU's masks, stream position or kill count\n", recs, bad);
    printf("\n== states at the event, by kills (extended rule); each world appears once per value of the last bounce it is alive for ==\n");
    for (int k = 0; k < 17; k++) if (ev[k]) {
        printf("%d kills: %llu states\n  most below SMIN at one time since update 9503:", k, ev[k]);
        for (int b = 0; b < 8; b++) if (evbad[k][b]) printf(" %d:%llu", b, evbad[k][b]);
        printf("\n  of those above 2, when the maximum was first reached: at 9503 %llu, 9504..9682 %llu, 9683..9862 %llu, later %llu\n", evbadt[k][0], evbadt[k][1], evbadt[k][2], evbadt[k][3]);
        printf("  hit rate by pick order:"); double h = 0, t = 0;
        for (int i = 0; i < 17; i++) { double x = evord[k][i][0] + evord[k][i][1]; if (x) printf(" %d:%.2f", i + 1, evord[k][i][1] / x); h += evord[k][i][1]; t += x; }
        if (t) printf("  overall %.3f", h / t);
        double tot = 0, mean = 0; for (auto &q : evfirst[k]) { tot += q.second; mean += q.first * q.second; }
        printf("\n  first final pick index: mean %.1f;", tot ? mean / tot : 0); for (auto &q : evfirst[k]) if (k >= 14 || q.second >= 0.03 * tot) printf(" %d:%.0f", q.first, q.second); printf("\n");
    }
    for (int pass = 0; pass < 2; pass++) {
        printf("\n== %s ==\n", pass ? "states the normal rule keeps (at most two missed picks and at most two below SMIN)" : "all dumped states (the run's own drop rule)");
        for (auto &kv : pass ? norm : all) {
            const Agg &a = kv.second; int st = kv.first;
            if (st >= 160) printf("at the event: %.0f states\n", a.n); else printf("past bounce %d: %.0f states%s\n", st, a.n, st == 155 ? " (scaled from a 1-in-64 sample)" : "");
            printf("  failures so far (missed pick or below SMIN):"); for (int i = 0; i < 8; i++) if (a.fail[i]) printf(" %d:%.0f", i, a.fail[i]); printf("\n");
            printf("    of which missed final picks:"); for (int i = 0; i < 8; i++) if (a.missh[i]) printf(" %d:%.0f", i, a.missh[i]);
            printf("   below SMIN:"); for (int i = 0; i < 8; i++) if (a.badh[i]) printf(" %d:%.0f", i, a.badh[i]); printf("\n");
            printf("  final picks still to come (Magikoopas with no failure and no final pick yet):"); for (int i = 0; i < 18; i++) if (a.pend[i]) printf(" %d:%.0f", i, a.pend[i]); printf("\n");
            for (int nf = 0; nf < 4; nf++) { double t = 0; for (int i = 0; i < 18; i++) t += a.joint[nf][i]; if (!t) continue; printf("    with %d failures, picks to come:", nf); for (int i = 0; i < 18; i++) if (a.joint[nf][i]) printf(" %d:%.0f", i, a.joint[nf][i]); printf("\n"); }
            printf("  hit rate of the picks these states have made, by order:"); double h = 0, t = 0;
            for (int i = 0; i < 17; i++) { double x = a.ordh[i][0] + a.ordh[i][1]; if (x) printf(" %d:%.2f", i + 1, a.ordh[i][1] / x); h += a.ordh[i][1]; t += x; }
            if (t) printf("  overall %.3f", h / t); printf("\n");
            printf("  first final pick starts at stream index:"); double tot = 0; for (auto &q : a.first) tot += q.second;
            for (auto &q : a.first) if (st > 155 || q.second >= 0.01 * tot) printf(" %d:%.0f", q.first, q.second); printf("\n");
        }
    }
}

int main(int argc, char **argv) {
    init_stream(R); params_default(&P);
    P.AUTH = 20; P.SMIN = -3.4f; P.W16 = 1; P.NW = 32; P.RHO = 0.0102f; P.TGT = 8091; P.KILL_EXT = 1;
    for (int k = 1; k < 10; k++) P.WK[k] -= 1.5f;
    if (sizeof(DumpRec) != 96) { fprintf(stderr, "unexpected struct size\n"); return 1; }
    if (argc >= 3 && !strcmp(argv[1], "draws")) { cmd_draws(argc, argv); return 0; }
    if (argc >= 3 && !strcmp(argv[1], "states")) { cmd_states(argc, argv); return 0; }
    fprintf(stderr, "usage: analyze draws <update> ... | analyze states <states_tag.bin> ...\n"); return 2;
}
