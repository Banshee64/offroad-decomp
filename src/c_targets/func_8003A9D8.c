/* kmc-flags: -g */
#include "offroad_draw.h"

extern s32 gHudBlitMode, gTextX;
extern DrawBlit gBlitCmd;
extern void GfxDrawSprite(DrawBlit *);

/* Blit a sprite into the rectangle at (x, y) of the given size. */
void HudDrawSpriteSized(s32 x, s32 y, s32 width, s32 height, DrawSprite *sprite,
                   s32 palBase, s32 imageBase)
{
    DrawBlit *blit;
    s32 right;
    s32 bottom;
    s32 mode = gHudBlitMode;
    s32 flags;
    s32 row;

    right = x + width;
    flags = sprite->flags;
    blit = &gBlitCmd;
    bottom = y + height;
    gTextX = right;
    blit->flags = flags | 0x200;
    if (mode) blit->flags = flags | 0x2200;
    gBlitCmd.palette = palBase + sprite->palette * 2;
    row = sprite->row;
    gBlitCmd.x0 = x;
    gBlitCmd.y0 = y;
    gBlitCmd.x1 = right;
    gBlitCmd.y1 = y;
    gBlitCmd.x2 = right;
    gBlitCmd.y2 = bottom;
    gBlitCmd.x3 = x;
    gBlitCmd.y3 = bottom;
    gBlitCmd.texture = imageBase + row * 128;
    gBlitCmd.st[0] = sprite->s;
    gBlitCmd.st[1] = sprite->s + sprite->width - 1;
    gBlitCmd.st[2] = ((sprite->height - 1) << 8) | (sprite->s + sprite->width - 1);
    gBlitCmd.st[3] = ((sprite->height - 1) << 8) | sprite->s;
    GfxDrawSprite(blit);
    gTextX++;
}
