/* kmc-flags: -g */

#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 image;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 x2;
    s32 y2;
    s32 x3;
    s32 y3;
    s32 u0;
    s32 u1;
    s32 tile0;
    s32 tile1;
    s32 palette;
} Blit;

extern Blit gBlitCmd;
extern void GfxDrawSprite(Blit *);

/* Blit the fixed rectangle 228..284 x 21..74 (mode 0x2000). */
void HudClearSpeedoBg(void)
{
    Blit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.image = 0;
    gBlitCmd.palette = 0;
    gBlitCmd.x0 = 228;
    gBlitCmd.x1 = 284;
    gBlitCmd.x2 = 284;
    gBlitCmd.x3 = 228;
    gBlitCmd.y0 = 21;
    gBlitCmd.y1 = 21;
    gBlitCmd.y2 = 74;
    gBlitCmd.y3 = 74;
    gBlitCmd.u0 = 0;
    gBlitCmd.u1 = 0;
    gBlitCmd.tile0 = 0;
    gBlitCmd.tile1 = 0;
    GfxDrawSprite(blit);
}
