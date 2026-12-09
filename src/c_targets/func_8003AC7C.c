/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 texels;
    s32 width;
    s32 height;
    s32 u;
    s32 palette;
} SpriteDef;

extern s32 gCountdownSpriteIds[];
extern SpriteDef gHudSprites[];
extern s32 gHudTexels;
extern s32 gHudPalette;
typedef struct {
    s32 flags;
    s32 image;
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
    s32 sx0;
    s32 sy0;
    s32 sx1;
    s32 sy1;
    s32 u0;
    s32 u1;
    s32 tile0;
    s32 tile1;
    s32 palette;
} Blit;

extern Blit gBlitCmd;
extern s32 gTextX;
extern s32 gTextY;
extern void GfxDrawSprite(Blit *);

/* Centre sprite id at 256x200 scaled by scale and fill the blit
   descriptor at gBlitCmd (field names are guesses). It must be a struct:
   in-struct stores keep the sprite-table reloads in retail order. */
void HudDrawCentredSprite(s32 id, float scale)
{
    SpriteDef *def = &gHudSprites[gCountdownSpriteIds[id]];
    float w = scale * def->width;
    float h = scale * def->height;
    s32 left, top, right, bottom;

    gBlitCmd.flags = def->flags | 0x200;
    gBlitCmd.image = gHudTexels + def->texels * 2;
    left = 256.0f - w * 0.5f;
    gBlitCmd.palette = gHudPalette + (def->palette << 7);
    top = 200.0f - h * 0.5f;
    gBlitCmd.x0 = left;
    gBlitCmd.sx1 = left;
    gBlitCmd.y0 = top;
    gBlitCmd.y1 = top;
    right = left + w - 1.0f;
    gBlitCmd.x1 = right;
    gBlitCmd.sx0 = right;
    bottom = top + h - 1.0f;
    gBlitCmd.sy0 = bottom;
    gBlitCmd.sy1 = bottom;
    gBlitCmd.u0 = def->u;
    gBlitCmd.u1 = def->u + def->width - 1;
    gBlitCmd.tile0 = ((def->height - 1) << 8) | (def->u + def->width - 1);
    gTextX = left;
    gTextY = top;
    gBlitCmd.tile1 = ((def->height - 1) << 8) | def->u;
    GfxDrawSprite(&gBlitCmd);
}
