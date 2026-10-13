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
    s32 x;
    s32 y;
    float angle;
} NeedleKey;

extern NeedleKey D_8006E778[];
extern Blit D_800969F0;
extern s32 D_800928E0;
extern s32 D_800CF618;
extern float func_8004239C(s32, float *);
extern void func_80015160(Blit *);

/* Draw a rotated needle sprite: interpolate centre and angle between key i
   and i + 1 by t, rotate the four corners (-11..2, -5..5) and blit. */
void func_8003A1A8(s32 i, float t, s32 dy)
{
    NeedleKey *k = &D_8006E778[i];
    float c, s;
    float cx, cy;
    float x0, y0, x1, y1, x2, y2, x3, y3;

    cx = (k->x + 402) + t * (k[1].x - k->x) + 0.5f;
    cy = (k->y + 265) + t * (k[1].y - k->y) + 0.5f;
    s = func_8004239C((k->angle + t * (k[1].angle - k->angle)) * 11930465.0f, &c);
    x0 = cx + (c * -11.0f + s * 5.0f);
    y0 = cy - (s * 11.0f + c * 5.0f);
    x1 = cx + (c * 2.0f + s * 5.0f);
    y1 = cy - (s * -2.0f + c * 5.0f);
    x2 = cx + (c * 2.0f - s * 5.0f);
    y2 = cy - (s * -2.0f - c * 5.0f);
    x3 = cx + (c * -11.0f - s * 5.0f);
    y3 = cy - (s * 11.0f - c * 5.0f);
    D_800969F0.flags = 0x300;
    D_800969F0.u0 = 0xA8;
    D_800969F0.u1 = 0xB5;
    D_800969F0.tile0 = 0xAB5;
    D_800969F0.tile1 = 0xAA8;
    D_800969F0.image = D_800928E0 + 0x60;
    D_800969F0.palette = D_800CF618 + 0x7800;
    D_800969F0.x0 = x0;
    D_800969F0.x1 = x1;
    D_800969F0.x2 = x2;
    D_800969F0.x3 = x3;
    D_800969F0.y0 = (s32)y0 + dy;
    D_800969F0.y1 = (s32)y1 + dy;
    D_800969F0.y2 = (s32)y2 + dy;
    D_800969F0.y3 = (s32)y3 + dy;
    func_80015160(&D_800969F0);
}
