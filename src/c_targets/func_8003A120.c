/* kmc-flags: -g */

#include "offroad_draw.h"

extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* Blit a solid rectangle (flags 0 selects mode 0x2000). */
void HudFillRect(s32 flags, s32 x, s32 y, s32 width, s32 height)
{
    DrawBlit *blit = &gBlitCmd;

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
