/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 gSpriteViewX;
extern s32 gSpriteQuadCenterY;
extern s32 gSpriteQuadDepth;
extern s32 gSpriteViewAngleZ;
extern s32 gSpriteViewAngleX;
extern s32 gSpriteViewAngleY;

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
