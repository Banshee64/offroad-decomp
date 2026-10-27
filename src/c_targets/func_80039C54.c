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

/* Blit the quad 437/500/500/402 x (y + 290)/(y + 270)/(y + 370)/(y + 370) (mode 0x2000). */
void func_80039C54(s32 y)
{
    Blit *blit = &D_800969F0;

    blit->flags = 0x2000;
    D_800969F0.image = 0;
    D_800969F0.palette = 0;
    D_800969F0.x0 = 437;
    D_800969F0.x1 = 500;
    D_800969F0.x2 = 500;
    D_800969F0.x3 = 402;
    D_800969F0.y0 = y + 290;
    D_800969F0.y1 = y + 270;
    D_800969F0.y2 = y + 370;
    D_800969F0.y3 = y + 370;
    D_800969F0.u0 = 0;
    D_800969F0.u1 = 0;
    D_800969F0.tile0 = 0;
    D_800969F0.tile1 = 0;
    func_80015160(blit);
}
