/* Sprite quads in 3D (0x800434E0-0x80043C50).
 * One retail object: a pad word follows it. */
/* module: 0x800434E0 0x80043C50 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"
#include "offroad_scheduler_matching.h"

extern s32 gSpriteViewAngleX;
extern s32 gSpriteViewAngleY;
extern s32 gSpriteViewAngleZ;
extern s32 gSpriteQuadDepth;
extern s32 gSpriteViewX;
extern s32 gSpriteQuadCenterY;
extern void VecRotEulerInt(s32 *, s32 *, s32 *);
extern float FloatRecipSafe(float);

/* Rotate an integer vector by the three-angle basis and truncate with a bias. */
void VecRotEulerInt(s32 *output, s32 *vector, s32 *angles)
{
    float mtx[3][4];
    float cx, cy, cz;
    float sx, sy, sz;

    sx = AngleSinCosLerp(angles[0], &cx);
    sy = AngleSinCosLerp(angles[1], &cy);
    sz = AngleSinCosLerp(angles[2], &cz);
    mtx[0][0] = cy * cz + sy * sx * sz;
    mtx[0][1] = cy * sz - sy * sx * cz;
    mtx[0][2] = sy * cx;
    mtx[1][0] = -(cx * sz);
    mtx[1][1] = cx * cz;
    mtx[1][2] = sx;
    mtx[2][0] = cy * sx * sz - sy * cz;
    mtx[2][1] = -(sy * sz) - cy * sx * cz;
    mtx[2][2] = cy * cx;
    output[0] = vector[0] * mtx[0][0] + vector[1] * mtx[0][1] + vector[2] * mtx[0][2] + 0.01f;
    output[1] = vector[0] * mtx[1][0] + vector[1] * mtx[1][1] + vector[2] * mtx[1][2] + 0.01f;
    output[2] = vector[0] * mtx[2][0] + vector[1] * mtx[2][1] + vector[2] * mtx[2][2] + 0.01f;
}

/* Fill the texture part of the gSpriteQuad blit: the four st corners from
 * the source's s/width/height offset by gSpriteSrcY and
 * gSpriteQuadOffsetS, flags 0x4900, palette = paletteBase + 2 * palette,
 * image = imageBase + 256 * row. */
void SpriteQuadSetTexture(DrawSprite3D *source, u32 paletteBase, u32 imageBase) {
    DrawBlit *packet = gSpriteQuad;
    u32 base = (gSpriteSrcY << 8) | (gSpriteQuadOffsetS + source->s);
    packet->st[0] = base;
    packet->st[1] = base + source->width;
    packet->st[2] = base + ((source->height << 8) | source->width);
    packet->st[3] = base + (source->height << 8);
    packet->flags = 0x4900;
    packet->palette = paletteBase + (source->palette << 1);
    packet->texture = imageBase + (source->row << 8);
}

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

/* Empty but for a 12-byte frame; the front-end overlay calls it after
 * SpriteQuadDraw3D. */
void SpriteQuadEndStub(void) {
    s32 local[3];
}

/* Set the sprite-quad view: screen x, centre y, depth and the three view
 * angles. */
void SpriteQuadSetView(s32 viewX, s32 centerY, s32 depth, s32 angleZ,
                   s32 angleX, s32 angleY) {
    gSpriteViewX = viewX;
    gSpriteQuadCenterY = centerY;
    gSpriteQuadDepth = depth;
    gSpriteViewAngleZ = angleZ;
    gSpriteViewAngleX = angleX;
    gSpriteViewAngleY = angleY;
}
