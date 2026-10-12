#include "offroad_types.h"
#define _LANGUAGE_C
#include <PR/mbi.h>
#include <PR/gbi.h>

extern Gfx *D_80103894;

int func_80016FC8(u32 image, u32 top, int left, u32 bottom, int right, u32 palette) {
    gDPLoadTextureTile_4b(D_80103894++, image - 0x80000000u,
        G_IM_FMT_CI, 256, 0, left, top, right, bottom, 0, 0, 0, 0, 0, 0, 0);
    gDPLoadTLUT_pal256(D_80103894++, palette - 0x80000000u);
    return 1;
}
