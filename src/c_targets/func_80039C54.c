/* kmc-flags: -g */

#include "offroad_draw.h"

extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* Blit the quad 437/500/500/402 x (y + 290)/(y + 270)/(y + 370)/(y + 370) (mode 0x2000: untextured, translucent dark; the HUD panel behind a gauge). */
void HudDrawTachPanel(s32 y)
{
    DrawBlit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.palette = 0;
    gBlitCmd.texture = 0;
    gBlitCmd.x0 = 437;
    gBlitCmd.x1 = 500;
    gBlitCmd.x2 = 500;
    gBlitCmd.x3 = 402;
    gBlitCmd.y0 = y + 290;
    gBlitCmd.y1 = y + 270;
    gBlitCmd.y2 = y + 370;
    gBlitCmd.y3 = y + 370;
    gBlitCmd.st[0] = 0;
    gBlitCmd.st[1] = 0;
    gBlitCmd.st[2] = 0;
    gBlitCmd.st[3] = 0;
    GfxDrawSprite(blit);
}
