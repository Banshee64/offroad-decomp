/* Sprite quad setup (472 bytes). Matching notes:
 * - The origin offsets are added to the x/y parameters in place at the top
 *   (`x += gTrackSpriteX; y += gTrackSpriteY;`) and `x -= scaledWidth * 0.05f` comes after
 *   the scale products: that sched1 order gives local-alloc retail's FP
 *   registers (scaledWidth f8, x f2, the 1.667 constant f2 before it).
 * - corner stores y0/y1, y2/y3, then x0/x3, x1/x2 (exact.py: x1 before x2).
 */
/* kmc-flags: -g */
#include "offroad_draw.h"

extern DrawBlit gBlitCmd;
extern u32 gTrackSpritePaletteBase;
extern u32 gTrackSpriteImageBase;
extern float gTrackSpriteX, gTrackSpriteY;
extern void GfxDrawSprite(DrawBlit *);

/* Queue `sprite` as a screen quad at (x, y) plus the gTrackSpriteX/Y
   origin, scaled 1.6 x 1.667 (x shifted left by 5% of the width), with
   texture coordinates from the sprite's s column and size (CI8: 256-byte rows). */
void HudDrawSpriteScaled(DrawSprite *sprite, float x, float y)
{
    float scaledWidth;
    float scaledHeight;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 t;
    s32 s;
    s32 sRight;
    s32 width;
    s32 height;

    x += gTrackSpriteX;
    y += gTrackSpriteY;
    gBlitCmd.flags = sprite->flags | 0x4200;
    gBlitCmd.palette = gTrackSpritePaletteBase + sprite->palette * 2;
    gBlitCmd.texture = gTrackSpriteImageBase + (sprite->row << 8);
    scaledWidth = (float)sprite->width * 1.6f;
    scaledHeight = (float)sprite->height * 1.66666663f;
    x -= scaledWidth * 0.05f;
    y0 = (s32)y;
    gBlitCmd.y0 = y0;
    gBlitCmd.y1 = y0;
    y1 = y0 + (s32)scaledHeight - 1;
    gBlitCmd.y2 = y1;
    gBlitCmd.y3 = y1;
    x0 = (s32)x;
    x1 = x0 + (s32)scaledWidth - 1;
    gBlitCmd.x0 = x0;
    gBlitCmd.x3 = x0;
    gBlitCmd.x1 = x1;
    gBlitCmd.x2 = x1;
    width = sprite->width;
    s = sprite->s;
    height = sprite->height;
    gBlitCmd.st[0] = s;
    t = (s32)(float)(height - 1) << 8;
    gBlitCmd.st[3] = s | t;
    sRight = (s32)(float)(width - 1) + s;
    gBlitCmd.st[1] = sRight;
    gBlitCmd.st[2] = sRight | t;
    GfxDrawSprite(&gBlitCmd);
}
