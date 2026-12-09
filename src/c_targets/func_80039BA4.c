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

/* Blit the rectangle 24..134 x (y + 72)..(y + 122) (mode 0x2000). */
void HudClearTimeBg(s32 y)
{
    Blit *blit = &gBlitCmd;

    blit->flags = 0x2000;
    gBlitCmd.image = 0;
    gBlitCmd.palette = 0;
    gBlitCmd.x0 = 24;
    gBlitCmd.x1 = 134;
    gBlitCmd.x2 = 134;
    gBlitCmd.x3 = 24;
    gBlitCmd.y0 = y + 72;
    gBlitCmd.y1 = y + 72;
    gBlitCmd.y2 = y + 122;
    gBlitCmd.y3 = y + 122;
    gBlitCmd.u0 = 0;
    gBlitCmd.u1 = 0;
    gBlitCmd.tile0 = 0;
    gBlitCmd.tile1 = 0;
    GfxDrawSprite(blit);
}
