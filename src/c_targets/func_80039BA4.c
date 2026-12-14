/* kmc-flags: -g */

#include "offroad_draw.h"

extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* Blit the rectangle 24..134 x (y + 72)..(y + 122) (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawTimePanel(s32 y)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 24;
    gBlitCmd.x1 = 134;
    gBlitCmd.x2 = 134;
    gBlitCmd.x3 = 24;
    gBlitCmd.y0 = y + 72;
    gBlitCmd.y1 = y + 72;
    gBlitCmd.y2 = y + 122;
    gBlitCmd.y3 = y + 122;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}
