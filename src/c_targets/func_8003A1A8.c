/* kmc-flags: -g */
#include "offroad_draw.h"

extern HudNeedleKey gTachNeedleKeys[];
extern DrawBlit gBlitCmd;
extern s32 gHudPaletteBase;
extern s32 gHudImageBase;
extern float AngleSinCosLerp(s32, float *);
extern void GfxDrawSprite(DrawBlit *);

/* Draw a rotated needle sprite: interpolate centre and angle between key
   keyIndex and keyIndex + 1 by blend, rotate the four corners (-11..2,
   -5..5) and blit, dy pixels lower. */
void HudDrawTachNeedle(s32 keyIndex, float blend, s32 dy)
{
    HudNeedleKey *key = &gTachNeedleKeys[keyIndex];
    float cosA, sinA;
    float cx, cy;
    float x0, y0, x1, y1, x2, y2, x3, y3;

    cx = (key->x + 402) + blend * (key[1].x - key->x) + 0.5f;
    cy = (key->y + 265) + blend * (key[1].y - key->y) + 0.5f;
    sinA = AngleSinCosLerp((key->angle + blend * (key[1].angle - key->angle)) * 11930465.0f, &cosA);
    x0 = cx + (cosA * -11.0f + sinA * 5.0f);
    y0 = cy - (sinA * 11.0f + cosA * 5.0f);
    x1 = cx + (cosA * 2.0f + sinA * 5.0f);
    y1 = cy - (sinA * -2.0f + cosA * 5.0f);
    x2 = cx + (cosA * 2.0f - sinA * 5.0f);
    y2 = cy - (sinA * -2.0f - cosA * 5.0f);
    x3 = cx + (cosA * -11.0f - sinA * 5.0f);
    y3 = cy - (sinA * 11.0f - cosA * 5.0f);
    gBlitCmd.flags = 0x300;
    gBlitCmd.st[0] = 0xA8;
    gBlitCmd.st[1] = 0xB5;
    gBlitCmd.st[2] = 0xAB5;
    gBlitCmd.st[3] = 0xAA8;
    gBlitCmd.palette = gHudPaletteBase + 0x60;
    gBlitCmd.texture = gHudImageBase + 0x7800;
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
