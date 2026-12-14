/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_draw.h"
extern u32 gHudBlitMode, gTextX, gTextY;
extern volatile DrawBlit gBlitCmd;
extern void GfxDrawSprite(volatile void *);

/* Blit HUD sprite descriptor (flags, palette, width, height, s, row) at (x,
 * y) with gBlitCmd, palette and image from the given bases; the text cursor
 * ends one past the right edge. flags and st[3] go through a non-volatile
 * view of gBlitCmd (command), as retail schedules them. */
void HudDrawSprite(volatile DrawSprite *descriptor, u32 x, u32 y, u32 paletteBase, u32 imageBase)
{
    DrawBlit *command;
    u32 width = descriptor->width;
    u32 flags = descriptor->flags;
    u32 mode = gHudBlitMode;
    u32 right;
    command = (DrawBlit *)&gBlitCmd;
    gTextY = y;
    right = x + width;
    gTextX = right;
    command->flags = flags | 0x200;
    if (mode) command->flags = flags | 0x2200;
    gBlitCmd.palette = paletteBase + descriptor->palette * 2;
    {
        u32 row = descriptor->row;
        u32 last = right - 1;
        gBlitCmd.x3 = x; gBlitCmd.x0 = x;
        gBlitCmd.y1 = y; gBlitCmd.y0 = y;
        gBlitCmd.x2 = last; gBlitCmd.x1 = last;
        gBlitCmd.texture = imageBase + row * 128;
    }
    {
        u32 bottom = y + descriptor->height - 1;
        gBlitCmd.y3 = bottom; gBlitCmd.y2 = bottom;
    }
    gBlitCmd.st[0] = descriptor->s;
    gBlitCmd.st[1] = descriptor->s + descriptor->width - 1;
    {
        u32 height = descriptor->height;
        u32 u = descriptor->s;
        u32 texWidth = descriptor->width;
        gBlitCmd.st[2] = ((height - 1) << 8) | (u + texWidth - 1);
    }
    {
        u32 height = descriptor->height;
        u32 u = descriptor->s;
        command->st[3] = ((height - 1) << 8) | u;
    }
    GfxDrawSprite(command);
    gTextX++;
}
