/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gSpriteViewAngleX;
extern s32 gSpriteViewAngleY;
extern s32 gSpriteViewAngleZ;
extern s32 gSpriteQuadDepth;
extern s32 gSpriteViewX;
extern s32 gSpriteQuadCenterY;
extern u32 *gSpriteQuad;
extern void VecRotEulerInt(s32 *, s32 *, s32 *);
extern float FloatRecipSafe(float);
extern void SpriteQuadSetTexture(u32 *, u32, u32);
extern void GfxDrawSprite(void *);

typedef struct {
    s32 originX;
    s32 originY;
    s32 corner[4][3];
} FourCornerInput;

/* Transform four origin-relative corners and emit the packet's screen pairs. */
void SpriteQuadDraw3D(FourCornerInput *input, u32 field4, u32 field38) {
    s32 phases[3];
    s32 transformed[3];
    s32 vector[3];
    float factor;

    phases[1] = gSpriteViewAngleY;
    phases[0] = gSpriteViewAngleX;
    phases[2] = gSpriteViewAngleZ;

#define PROJECT_CORNER(index, offset) { \
    s32 screenX, screenY, t; \
    vector[0] = input->corner[index][0] + input->originX - 256; \
    vector[1] = input->corner[index][1] + input->originY - 200; \
    vector[2] = input->corner[index][2]; \
    VecRotEulerInt(transformed, vector, phases); \
    factor = FloatRecipSafe((float)(transformed[2] + gSpriteQuadDepth) + 256.0f) * 256.0f; \
    if (factor < 0.0f) factor = -factor; \
    screenX = gSpriteViewX + 256; \
    gSpriteQuad[offset] = (s32)(factor * (float)transformed[0] + 0.01f) + screenX; \
    t = (s32)(factor * (float)transformed[1] + 0.01f); \
    screenY = gSpriteQuadCenterY + 200; \
    gSpriteQuad[offset + 1] = t + screenY; }

    PROJECT_CORNER(0, 2);
    PROJECT_CORNER(1, 4);
    PROJECT_CORNER(2, 6);
    PROJECT_CORNER(3, 8);
#undef PROJECT_CORNER

    SpriteQuadSetTexture((u32 *)input, field4, field38);
    GfxDrawSprite(gSpriteQuad);
}
