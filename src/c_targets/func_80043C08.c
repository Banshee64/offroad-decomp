/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"

extern s32 gSpriteViewX;
extern s32 gSpriteQuadCenterY;
extern s32 gSpriteQuadDepth;
extern s32 gSpriteViewAngleZ;
extern s32 gSpriteViewAngleX;
extern s32 gSpriteViewAngleY;

void SpriteQuadSetView(s32 screenX, s32 screenY, s32 phaseOffset, s32 transformState,
                   s32 originX, s32 originY) {
    gSpriteViewX = screenX;
    gSpriteQuadCenterY = screenY;
    gSpriteQuadDepth = phaseOffset;
    gSpriteViewAngleZ = transformState;
    gSpriteViewAngleX = originX;
    gSpriteViewAngleY = originY;
}
