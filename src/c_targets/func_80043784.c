/* kmc-flags: -g */
#include "offroad_draw.h"

extern s32 gSpriteViewAngleX;
extern s32 gSpriteViewAngleY;
extern s32 gSpriteViewAngleZ;
extern s32 gSpriteQuadDepth;
extern s32 gSpriteViewX;
extern s32 gSpriteQuadCenterY;
extern DrawBlit *gSpriteQuad;
extern void VecRotEulerInt(s32 *, s32 *, s32 *);
extern float FloatRecipSafe(float);
extern void SpriteQuadSetTexture(DrawSprite3D *, u32, u32);
extern void GfxDrawSprite(DrawBlit *);

/* Transform four origin-relative corners and emit the packet's screen pairs. */
void SpriteQuadDraw3D(DrawSprite3D *input, u32 paletteBase, u32 imageBase) {
    s32 phases[3];
    s32 transformed[3];
    s32 vector[3];
    float factor;

    phases[1] = gSpriteViewAngleY;
    phases[0] = gSpriteViewAngleX;
    phases[2] = gSpriteViewAngleZ;

#define PROJECT_CORNER(index, x, y) { \
    s32 screenX, screenY, t; \
    vector[0] = input->corner[index][0] + input->originX - 256; \
    vector[1] = input->corner[index][1] + input->originY - 200; \
    vector[2] = input->corner[index][2]; \
    VecRotEulerInt(transformed, vector, phases); \
    factor = FloatRecipSafe((float)(transformed[2] + gSpriteQuadDepth) + 256.0f) * 256.0f; \
    if (factor < 0.0f) factor = -factor; \
    screenX = gSpriteViewX + 256; \
    gSpriteQuad->x = (s32)(factor * (float)transformed[0] + 0.01f) + screenX; \
    t = (s32)(factor * (float)transformed[1] + 0.01f); \
    screenY = gSpriteQuadCenterY + 200; \
    gSpriteQuad->y = t + screenY; }

    PROJECT_CORNER(0, x0, y0);
    PROJECT_CORNER(1, x1, y1);
    PROJECT_CORNER(2, x2, y2);
    PROJECT_CORNER(3, x3, y3);
#undef PROJECT_CORNER

    SpriteQuadSetTexture(input, paletteBase, imageBase);
    GfxDrawSprite(gSpriteQuad);
}
