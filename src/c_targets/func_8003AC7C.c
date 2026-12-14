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
    DrawSprite *sprite = &gHudSprites[gCountdownSpriteIds[id]];
    float scaledWidth = scale * sprite->width;
    float scaledHeight = scale * sprite->height;
    s32 left, top, right, bottom;

    gBlitCmd.flags = sprite->flags | 0x200;
    gBlitCmd.palette = gHudPaletteBase + sprite->palette * 2;
    left = 256.0f - scaledWidth * 0.5f;
    gBlitCmd.texture = gHudImageBase + (sprite->row << 7);
    top = 200.0f - scaledHeight * 0.5f;
    gBlitCmd.x0 = left;
    gBlitCmd.x3 = left;
    gBlitCmd.y0 = top;
    gBlitCmd.y1 = top;
    right = left + scaledWidth - 1.0f;
    gBlitCmd.x1 = right;
    gBlitCmd.x2 = right;
    bottom = top + scaledHeight - 1.0f;
    gBlitCmd.y2 = bottom;
    gBlitCmd.y3 = bottom;
    gBlitCmd.st[0] = sprite->s;
    gBlitCmd.st[1] = sprite->s + sprite->width - 1;
    gBlitCmd.st[2] = ((sprite->height - 1) << 8) | (sprite->s + sprite->width - 1);
    gTextX = left;
    gTextY = top;
    gBlitCmd.st[3] = ((sprite->height - 1) << 8) | sprite->s;
    GfxDrawSprite(&gBlitCmd);
}
