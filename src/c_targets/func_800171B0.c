#include "offroad_types.h"
#define _LANGUAGE_C
#include <PR/mbi.h>
#include <PR/gbi.h>

extern Gfx *gDisplayListHead;

/* Load a CI8 image tile (rows of 256 texels; top/left/bottom/right in texels) and
   its 256-colour palette into TMEM. image and palette are KSEG0 addresses. */
int GfxLoadTileCI8(u32 image, u32 top, int left, u32 bottom, int right, u32 palette) {
    gDPLoadTextureTile(gDisplayListHead++, image - 0x80000000u,
        G_IM_FMT_CI, G_IM_SIZ_8b, 256, 0, left, top, right, bottom,
        0, 0, 0, 0, 0, 0, 0);
    gDPLoadTLUT_pal256(gDisplayListHead++, palette - 0x80000000u);
    return 1;
}
