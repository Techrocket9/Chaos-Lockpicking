/* chamber_tilegen.c: writes chamber_tiles.h, the table of chamber.h's ch_tile_code (a constant; speed only).
   cc -DCH_NO_TILE_TAB -o /tmp/tilegen levels/3V8-C74-BMF/sim/chamber_tilegen.c -lm && /tmp/tilegen > levels/3V8-C74-BMF/sim/chamber_tiles.h */
#include <stdio.h>
#include "chamber.h"
int main(void) {
    printf("/* chamber_tiles.h: written by chamber_tilegen.c from chamber.h's ch_tile_code; rows %d..%d, columns 0..%d. Do not edit. */\n", CH_TY0, CH_TY0 + CH_TH - 1, CH_TW - 1);
    printf("static const uint8_t CH_TILE_TAB[%d * %d] = {\n", CH_TW, CH_TH);
    for (int ty = CH_TY0; ty < CH_TY0 + CH_TH; ty++) { printf("   "); for (int tx = 0; tx < CH_TW; tx++) printf(" %d,", ch_tile_code(tx, ty)); printf("\n"); }
    printf("};\n"); return 0;
}
