#include "offroad_types.h"
#define _LANGUAGE_C
#include <PR/mbi.h>
#include <PR/gbi.h>

extern Gfx *gDisplayListHead;

int GfxLoadTileCI4(u32 image, u32 top, int left, u32 bottom, int right, u32 palette) {
    gDPLoadTextureTile_4b(gDisplayListHead++, image - 0x80000000u,
        G_IM_FMT_CI, 256, 0, left, top, right, bottom, 0, 0, 0, 0, 0, 0, 0);
    gDPLoadTLUT_pal256(gDisplayListHead++, palette - 0x80000000u);
    return 1;
}
