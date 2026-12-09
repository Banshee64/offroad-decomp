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

extern NeedleKey gTachNeedleKeys[];
extern Blit gBlitCmd;
extern s32 gHudTexels;
extern s32 gHudPalette;
extern float AngleSinCosLerp(s32, float *);
extern void GfxDrawSprite(Blit *);

/* Draw a rotated needle sprite: interpolate centre and angle between key i
   and i + 1 by t, rotate the four corners (-11..2, -5..5) and blit. */
void HudDrawTachNeedle(s32 i, float t, s32 dy)
{
    NeedleKey *k = &gTachNeedleKeys[i];
    float c, s;
    float cx, cy;
    float x0, y0, x1, y1, x2, y2, x3, y3;

    cx = (k->x + 402) + t * (k[1].x - k->x) + 0.5f;
    cy = (k->y + 265) + t * (k[1].y - k->y) + 0.5f;
    s = AngleSinCosLerp((k->angle + t * (k[1].angle - k->angle)) * 11930465.0f, &c);
    x0 = cx + (c * -11.0f + s * 5.0f);
    y0 = cy - (s * 11.0f + c * 5.0f);
    x1 = cx + (c * 2.0f + s * 5.0f);
    y1 = cy - (s * -2.0f + c * 5.0f);
    x2 = cx + (c * 2.0f - s * 5.0f);
    y2 = cy - (s * -2.0f - c * 5.0f);
    x3 = cx + (c * -11.0f - s * 5.0f);
    y3 = cy - (s * 11.0f - c * 5.0f);
    gBlitCmd.flags = 0x300;
    gBlitCmd.u0 = 0xA8;
    gBlitCmd.u1 = 0xB5;
    gBlitCmd.tile0 = 0xAB5;
    gBlitCmd.tile1 = 0xAA8;
    gBlitCmd.image = gHudTexels + 0x60;
    gBlitCmd.palette = gHudPalette + 0x7800;
    gBlitCmd.x0 = x0;
    gBlitCmd.x1 = x1;
    gBlitCmd.x2 = x2;
    gBlitCmd.x3 = x3;
    gBlitCmd.y0 = (s32)y0 + dy;
    gBlitCmd.y1 = (s32)y1 + dy;
    gBlitCmd.y2 = (s32)y2 + dy;
    gBlitCmd.y3 = (s32)y3 + dy;
    GfxDrawSprite(&gBlitCmd);
}
