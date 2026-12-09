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

typedef struct {
    s32 flags;
    s32 offset;
    s32 width;
    s32 height;
    s32 u;
    s32 palette;
} Sprite;

extern s32 gHudBlitMode, gTextX;
extern Blit gBlitCmd;
extern void GfxDrawSprite(Blit *);

/* Blit a sprite into the rectangle at (x, y) of the given size. */
void HudDrawSpriteSized(s32 x, s32 y, s32 width, s32 height, Sprite *sprite,
                   s32 texels, s32 palettes)
{
    Blit *blit;
    s32 right;
    s32 bottom;
    s32 mode = gHudBlitMode;
    s32 flags;
    s32 pal;

    right = x + width;
    flags = sprite->flags;
    blit = &gBlitCmd;
    bottom = y + height;
    gTextX = right;
    blit->flags = flags | 0x200;
    if (mode) blit->flags = flags | 0x2200;
    gBlitCmd.image = texels + sprite->offset * 2;
    pal = sprite->palette;
    gBlitCmd.x0 = x;
    gBlitCmd.y0 = y;
    gBlitCmd.x1 = right;
    gBlitCmd.y1 = y;
    gBlitCmd.x2 = right;
    gBlitCmd.y2 = bottom;
    gBlitCmd.x3 = x;
    gBlitCmd.y3 = bottom;
    gBlitCmd.palette = palettes + pal * 128;
    gBlitCmd.u0 = sprite->u;
    gBlitCmd.u1 = sprite->u + sprite->width - 1;
    gBlitCmd.tile0 = ((sprite->height - 1) << 8) | (sprite->u + sprite->width - 1);
    gBlitCmd.tile1 = ((sprite->height - 1) << 8) | sprite->u;
    GfxDrawSprite(blit);
    gTextX++;
}
