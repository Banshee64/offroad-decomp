/* Sprite quad setup (472 bytes). Matching notes:
 * - The origin offsets are added to the x/y parameters in place at the top
 *   (`x += gTrackSpriteX; y += gTrackSpriteY;`) and `x -= w * 0.05f` comes after
 *   the scale products: that sched1 order gives local-alloc retail's FP
 *   registers (w f8, x f2, the 1.667 constant f2 before it).
 * - y0/y0b, y1/y1b, then x0/x0b, x1/x1b stores (exact.py: x1 before x1b).
 */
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

extern QuadCommand gBlitCmd;
extern u32 gTrackSpriteTexels;
extern u32 gTrackSpritePalette;
extern float gTrackSpriteX, gTrackSpriteY;
extern void GfxDrawSprite(QuadCommand *);

/* Queue `sprite` as a screen quad at (x, y) plus the gTrackSpriteX/D4
   origin, scaled 1.6 x 1.667 (x shifted left by 5% of the width), with
   texture coordinates from sprite field 4 and the sprite size. */
void HudDrawSpriteScaled(SpriteDesc *sprite, float x, float y)
{
    float w;
    float h;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 t;
    s32 s;
    s32 s1;
    s32 width;
    s32 height;

    x += gTrackSpriteX;
    y += gTrackSpriteY;
    gBlitCmd.flags = sprite->flags | 0x4200;
    gBlitCmd.image = gTrackSpriteTexels + sprite->image * 2;
    gBlitCmd.palette = gTrackSpritePalette + (sprite->palette << 8);
    w = (float)sprite->width * 1.6f;
    h = (float)sprite->height * 1.66666663f;
    x -= w * 0.05f;
    y0 = (s32)y;
    gBlitCmd.y0 = y0;
    gBlitCmd.y0b = y0;
    y1 = y0 + (s32)h - 1;
    gBlitCmd.y1 = y1;
    gBlitCmd.y1b = y1;
    x0 = (s32)x;
    x1 = x0 + (s32)w - 1;
    gBlitCmd.x0 = x0;
    gBlitCmd.x0b = x0;
    gBlitCmd.x1 = x1;
    gBlitCmd.x1b = x1;
    width = sprite->width;
    s = sprite->s;
    height = sprite->height;
    gBlitCmd.s0 = s;
    t = (s32)(float)(height - 1) << 8;
    gBlitCmd.st0 = s | t;
    s1 = (s32)(float)(width - 1) + s;
    gBlitCmd.s1 = s1;
    gBlitCmd.st1 = s1 | t;
    GfxDrawSprite(&gBlitCmd);
}
