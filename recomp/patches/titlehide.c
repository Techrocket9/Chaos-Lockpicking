// Chaos-Lockpicking: no title-screen overlay while the title course is played (copied to
// recomp/games/smm2/titlehide.c by apply.sh).
//
// The lock course runs as the title-screen course (make_title_mod.py), so the game draws its title layout over it:
// the SUPER MARIO MAKER 2 logo, the "Press L + R" bar, the copyright line and the version number.
//
// LOCK_HIDE_TITLE=1: that layout is not drawn. Each frame the title page's Wait state runs (the state it stays in
// until L + R is pressed), the visible bit of the layout's root pane is cleared after the game's own state function.
// Nothing else is touched: the page, its states, its animations and its input handling run as before, and the course
// behind it (the player, the actors, the random generators, the course's own HUD) is a different part of the game.
// Unset, this file does nothing.
//
// The hook is called from the title-letters mod's override of the Wait state (mods/title_letters/title_letters.c,
// t_wait; apply.sh adds the call): the dispatcher takes the first override registered for an address, so a second
// override of the same function would never run. Offsets are that mod's, v3.0.3.
#include <stdbool.h>
#include <stdint.h>

#include "../../runtime/hle.h"

#define OWNER_PAGE 0x288   // the title's state owner (x0 of the state functions) -> its layout page
#define PAGE_LAYOUT 0x1e8  // page -> the layout
#define LAYOUT_ROOT 0x380  // layout -> RootPane
#define PANE_FLAGS 0x58    // pane: bit 0 = visible

static bool on_heap(uint64_t a) { return a >= HEAP_BASE && a < HEAP_BASE + HEAP_MAX - 0x1000 && !(a & 7); }
static uint64_t ld64(uint64_t a) { return *(volatile uint64_t *)(uintptr_t)a; }

void lock_title_wait(Cpu *c, uint64_t owner) {
    (void)c;
    if (!ENV("LOCK_HIDE_TITLE") || !on_heap(owner)) return;
    uint64_t page = ld64(owner + OWNER_PAGE);
    uint64_t lay = on_heap(page) ? ld64(page + PAGE_LAYOUT) : 0;
    uint64_t root = on_heap(lay) ? ld64(lay + LAYOUT_ROOT) : 0;
    if (!on_heap(root)) return;
    volatile uint8_t *flags = (volatile uint8_t *)(uintptr_t)(root + PANE_FLAGS);
    static uint64_t logged;
    if (logged != root) {
        logged = root;
        LOG("[lock] title layout hidden (root pane %llx, flags %#x)\n", (unsigned long long)root, *flags);
    }
    if (*flags & 1) *flags &= (uint8_t)~1u;
}
