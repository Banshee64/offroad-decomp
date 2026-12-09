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

/* Blit the quad 437/500/500/402 x (y + 290)/(y + 270)/(y + 370)/(y + 370) (mode 0x2000). */
void HudClearTachBg(s32 y)
{
    Blit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.image = 0;
    gBlitCmd.palette = 0;
    gBlitCmd.x0 = 437;
    gBlitCmd.x1 = 500;
    gBlitCmd.x2 = 500;
    gBlitCmd.x3 = 402;
    gBlitCmd.y0 = y + 290;
    gBlitCmd.y1 = y + 270;
    gBlitCmd.y2 = y + 370;
    gBlitCmd.y3 = y + 370;
    gBlitCmd.u0 = 0;
    gBlitCmd.u1 = 0;
    gBlitCmd.tile0 = 0;
    gBlitCmd.tile1 = 0;
    GfxDrawSprite(blit);
}
