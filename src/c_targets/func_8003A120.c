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

/* Blit a solid rectangle (flags 0 selects mode 0x2000). */
void HudFillRect(s32 flags, s32 x, s32 y, s32 width, s32 height)
{
    Blit *blit = &gBlitCmd;

    blit->flags = flags;
    if (!flags) blit->flags = 0x2000;
    gBlitCmd.x2 = x + width;
    gBlitCmd.x1 = x + width;
    gBlitCmd.x3 = x;
    gBlitCmd.x0 = x;
    gBlitCmd.y1 = y;
    gBlitCmd.y0 = y;
    gBlitCmd.y3 = y + height;
    gBlitCmd.y2 = y + height;
    GfxDrawSprite(blit);
}
