/* kmc-flags: -g */
#include "offroad_draw.h"

extern s32 gCountdownSpriteIds[];
extern DrawSprite gHudSprites[];
extern s32 gHudPaletteBase;
extern s32 gHudImageBase;
extern DrawBlit gBlitCmd;
extern s32 gTextX;
extern s32 gTextY;
extern void GfxDrawSprite(DrawBlit *);

/* Centre sprite id at 256x200 scaled by scale and fill the blit
   descriptor at gBlitCmd. It must be a struct:
   in-struct stores keep the sprite-table reloads in retail order. */
void HudDrawCentredSprite(s32 id, float scale)
{
    DrawSprite *def = &gHudSprites[gCountdownSpriteIds[id]];
    float w = scale * def->width;
    float h = scale * def->height;
    s32 left, top, right, bottom;

    gBlitCmd.flags = def->flags | 0x200;
    gBlitCmd.palette = gHudPaletteBase + def->palette * 2;
    left = 256.0f - w * 0.5f;
    gBlitCmd.texture = gHudImageBase + (def->row << 7);
    top = 200.0f - h * 0.5f;
    gBlitCmd.x0 = left;
    gBlitCmd.x3 = left;
    gBlitCmd.y0 = top;
    gBlitCmd.y1 = top;
    right = left + w - 1.0f;
    gBlitCmd.x1 = right;
    gBlitCmd.x2 = right;
    bottom = top + h - 1.0f;
    gBlitCmd.y2 = bottom;
    gBlitCmd.y3 = bottom;
    gBlitCmd.st[0] = def->s;
    gBlitCmd.st[1] = def->s + def->width - 1;
    gBlitCmd.st[2] = ((def->height - 1) << 8) | (def->s + def->width - 1);
    gTextX = left;
    gTextY = top;
    gBlitCmd.st[3] = ((def->height - 1) << 8) | def->s;
    GfxDrawSprite(&gBlitCmd);
}
