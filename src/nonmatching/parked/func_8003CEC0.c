/* Parked non-matching draft (2026-10-12): asm_diff penalty 1405.
 * Stores and integer half match up to registers; retail schedules the
 * float block differently (0.05 and 1.667 constants loaded first).
 * 2026-10-22 (pass 28): a dependency-checked statement-order climb took
 * kscore 42 -> 30 of 118 (this order); random orders score 77+. Left: the
 * float block's constant/load order and FP registers. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u32 image;
    s32 x0, y0;
    s32 x1, y0b;
    s32 x1b, y1;
    s32 x0b, y1b;
    s32 s0, s1;
    s32 st1;
    s32 st0;
    u32 palette;
} QuadCommand;

typedef struct {
    u32 flags;
    s32 image;
    s32 width;
    s32 height;
    s32 s;
    s32 palette;
} SpriteDesc;

extern QuadCommand D_800969F0;
extern u32 D_800971B8;
extern u32 D_801001C8;
extern float D_800963D0, D_800963D4;
extern void func_80015160(QuadCommand *);

/* Queue `sprite` as a screen quad at (x, y) plus the D_800963D0/D4
   origin, scaled 1.6 x 1.667 (x shifted left by 5% of the width), with
   texture coordinates from sprite field 4 and the sprite size. */
void func_8003CEC0(SpriteDesc *sprite, float x, float y)
{
    float w;
    float h;
    float xoff;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 t;
    s32 s;
    s32 s1;
    s32 width;
    s32 height;

    y0 = (s32)(y + D_800963D4);
    D_800969F0.flags = sprite->flags | 0x4200;
    D_800969F0.image = D_800971B8 + sprite->image * 2;
    D_800969F0.palette = D_801001C8 + (sprite->palette << 8);
    w = (float)sprite->width * 1.6f;
    h = (float)sprite->height * 1.66666663f;
    y1 = y0 + (s32)h - 1;
    D_800969F0.y1 = y1;
    xoff = w * 0.05f;
    x0 = (s32)(x + D_800963D0 - xoff);
    D_800969F0.y1b = y1;
    x1 = x0 + (s32)w - 1;
    D_800969F0.y0 = y0;
    D_800969F0.x0 = x0;
    D_800969F0.y0b = y0;
    D_800969F0.x0b = x0;
    D_800969F0.x1b = x1;
    D_800969F0.x1 = x1;
    width = sprite->width;
    s = sprite->s;
    height = sprite->height;
    D_800969F0.s0 = s;
    t = (s32)(float)(height - 1) << 8;
    D_800969F0.st0 = s | t;
    s1 = (s32)(float)(width - 1) + s;
    D_800969F0.s1 = s1;
    D_800969F0.st1 = s1 | t;
    func_80015160(&D_800969F0);
}
