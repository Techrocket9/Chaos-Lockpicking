/* solid_static_rectgen.c: writes solid_static_rect.h, the cells of solid_static.h's grid that hold each static shape
   (speed only: solid_static_cast's "seen" test in closed form). Every shape's cells form a rectangle and no cell lists a
   shape twice (checked here; the program fails otherwise).
   cc -o /tmp/rectgen solid_static_rectgen.c && /tmp/rectgen > solid_static_rect.h */
#include <stdio.h>
#include <stdint.h>
#include "solid_static.h"
int main(void) {
    enum { NX = SOLID_SC_X1 - SOLID_SC_X0 + 1, NY = SOLID_SC_Y1 - SOLID_SC_Y0 + 1 };
    static int cnt[SOLID_NSTATIC], x0[SOLID_NSTATIC], x1[SOLID_NSTATIC], y0[SOLID_NSTATIC], y1[SOLID_NSTATIC];
    for (int i = 0; i < SOLID_NSTATIC; i++) { x0[i] = y0[i] = 1 << 20; x1[i] = y1[i] = -(1 << 20); }
    for (int cy = 0; cy < NY; cy++) for (int cx = 0; cx < NX; cx++) { int c = cy * NX + cx;
        for (int j = solid_static_cell[c]; j < solid_static_cell[c + 1]; j++) { int i = solid_static_list[j]; cnt[i]++;
            if (cx < x0[i]) x0[i] = cx; if (cx > x1[i]) x1[i] = cx; if (cy < y0[i]) y0[i] = cy; if (cy > y1[i]) y1[i] = cy; } }
    for (int i = 0; i < SOLID_NSTATIC; i++) if (cnt[i] != (x1[i] - x0[i] + 1) * (y1[i] - y0[i] + 1)) { fprintf(stderr, "shape %d: cells not a rectangle\n", i); return 1; }
    printf("/* solid_static_rect.h: written by solid_static_rectgen.c from solid_static.h. Do not edit. For each static shape the\n"
           "   grid cells that list it, x0, x1, y0, y1 (absolute cell numbers), or x0 > x1 for a shape listed in one cell only. */\n");
    printf("static const signed char solid_static_rect[%d][4] = {\n", SOLID_NSTATIC);
    for (int i = 0; i < SOLID_NSTATIC; i++) {
        if (cnt[i] <= 1) printf("    {1, 0, 0, 0},\n");
        else printf("    {%d, %d, %d, %d},\n", x0[i] + SOLID_SC_X0, x1[i] + SOLID_SC_X0, y0[i] + SOLID_SC_Y0 - 64, y1[i] + SOLID_SC_Y0 - 64);
    }
    printf("};\n#define SOLID_STATIC_RECT_Y 64   /* y0, y1 are stored less this */\n"); return 0;
}
