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

extern s32 D_80103370, D_8010220C;
extern Blit D_800969F0;
extern void func_80015160(Blit *);

/* Blit a sprite into the rectangle at (x, y) of the given size. */
void func_8003A9D8(s32 x, s32 y, s32 width, s32 height, Sprite *sprite,
                   s32 texels, s32 palettes)
{
    Blit *blit;
    s32 right;
    s32 bottom;
    s32 mode = D_80103370;
    s32 flags;
    s32 pal;

    right = x + width;
    flags = sprite->flags;
    blit = &D_800969F0;
    bottom = y + height;
    D_8010220C = right;
    blit->flags = flags | 0x200;
    if (mode) blit->flags = flags | 0x2200;
    D_800969F0.image = texels + sprite->offset * 2;
    pal = sprite->palette;
    D_800969F0.x0 = x;
    D_800969F0.y0 = y;
    D_800969F0.x1 = right;
    D_800969F0.y1 = y;
    D_800969F0.x2 = right;
    D_800969F0.y2 = bottom;
    D_800969F0.x3 = x;
    D_800969F0.y3 = bottom;
    D_800969F0.palette = palettes + pal * 128;
    D_800969F0.u0 = sprite->u;
    D_800969F0.u1 = sprite->u + sprite->width - 1;
    D_800969F0.tile0 = ((sprite->height - 1) << 8) | (sprite->u + sprite->width - 1);
    D_800969F0.tile1 = ((sprite->height - 1) << 8) | sprite->u;
    func_80015160(blit);
    D_8010220C++;
}
