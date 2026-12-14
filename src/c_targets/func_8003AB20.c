/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_draw.h"
extern u32 gHudBlitMode, gTextX, gTextY;
extern volatile DrawBlit gBlitCmd;
extern void GfxDrawSprite(volatile void *);

/* Blit HUD sprite descriptor (flags, palette, width, height, s, row) at (x,
 * y) with gBlitCmd, palette and image from the given bases; the text cursor
 * ends one past the right edge. */
void HudDrawSprite(volatile u32 *descriptor, u32 x, u32 y, u32 paletteBase, u32 imageBase)
{
    u32 * command;
    u32 width = descriptor[2];
    u32 flags = descriptor[0];
    u32 mode = gHudBlitMode;
    u32 right;
    command = (u32 *)&gBlitCmd;
    gTextY = y;
    right = x + width;
    gTextX = right;
    *command = flags | 0x200;
    if (mode) *command = flags | 0x2200;
    gBlitCmd.palette = paletteBase + descriptor[1] * 2;
    {
        u32 row = descriptor[5];
        u32 last = right - 1;
        gBlitCmd.x3 = x; gBlitCmd.x0 = x;
        gBlitCmd.y1 = y; gBlitCmd.y0 = y;
        gBlitCmd.x2 = last; gBlitCmd.x1 = last;
        gBlitCmd.texture = imageBase + row * 128;
    }
    {
        u32 bottom = y + descriptor[3] - 1;
        gBlitCmd.y3 = bottom; gBlitCmd.y2 = bottom;
    }
    gBlitCmd.st[0] = descriptor[4];
    gBlitCmd.st[1] = descriptor[4] + descriptor[2] - 1;
    {
        u32 height = descriptor[3];
        u32 u = descriptor[4];
        u32 texWidth = descriptor[2];
        gBlitCmd.st[2] = ((height - 1) << 8) | (u + texWidth - 1);
    }
    {
        u32 height = descriptor[3];
        u32 u = descriptor[4];
        command[13] = ((height - 1) << 8) | u;
    }
    GfxDrawSprite(command);
    gTextX++;
}
