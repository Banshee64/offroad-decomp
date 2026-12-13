/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_draw.h"
extern u32 gHudBlitMode, gTextX, gTextY;
extern volatile DrawBlit gBlitCmd;
extern void GfxDrawSprite(volatile void *);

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
        u32 palette = descriptor[5];
        u32 last = right - 1;
        gBlitCmd.x3 = x; gBlitCmd.x0 = x;
        gBlitCmd.y1 = y; gBlitCmd.y0 = y;
        gBlitCmd.x2 = last; gBlitCmd.x1 = last;
        gBlitCmd.texture = imageBase + palette * 128;
    }
    {
        u32 bottom = y + descriptor[3] - 1;
        gBlitCmd.y3 = bottom; gBlitCmd.y2 = bottom;
    }
    gBlitCmd.st[0] = descriptor[4];
    gBlitCmd.st[1] = descriptor[4] + descriptor[2] - 1;
    {
        u32 h = descriptor[3];
        u32 u = descriptor[4];
        u32 w = descriptor[2];
        gBlitCmd.st[2] = ((h - 1) << 8) | (u + w - 1);
    }
    {
        u32 h = descriptor[3];
        u32 u = descriptor[4];
        command[13] = ((h - 1) << 8) | u;
    }
    GfxDrawSprite(command);
    gTextX++;
}
