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

extern Blit D_800969F0;
extern void func_80015160(Blit *);

/* Blit a solid rectangle (flags 0 selects mode 0x2000). */
void func_8003A120(s32 flags, s32 x, s32 y, s32 width, s32 height)
{
    Blit *blit = &D_800969F0;

    blit->flags = flags;
    if (!flags) blit->flags = 0x2000;
    D_800969F0.x2 = x + width;
    D_800969F0.x1 = x + width;
    D_800969F0.x3 = x;
    D_800969F0.x0 = x;
    D_800969F0.y1 = y;
    D_800969F0.y0 = y;
    D_800969F0.y3 = y + height;
    D_800969F0.y2 = y + height;
    func_80015160(blit);
}
