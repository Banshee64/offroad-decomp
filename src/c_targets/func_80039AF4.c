/* kmc-flags: -g */

#include "offroad_draw.h"

extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* Blit the fixed rectangle 228..284 x 21..74 (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawSpeedoPanel(void)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 228;
    gBlitCmd.x1 = 284;
    gBlitCmd.x2 = 284;
    gBlitCmd.x3 = 228;
    gBlitCmd.y0 = 21;
    gBlitCmd.y1 = 21;
    gBlitCmd.y2 = 74;
    gBlitCmd.y3 = 74;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}
