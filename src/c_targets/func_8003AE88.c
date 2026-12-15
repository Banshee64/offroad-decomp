/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern u32 D_801BE8B0[];
/* Blink a HUD sprite (D_801BE8B0 = gHudSprites[13]) at (x, y):
 * gHudBlinkTimer counts down by gFrameTicks, drawn while positive, re-armed
 * to 20 below -10. */
void HudBlinkSprite(u32 x, u32 y)
{
    s32 counter = (u32)gHudBlinkTimer - (u32)gFrameTicks;
    gHudBlinkTimer = counter;
    if (counter > 0)
        HudDrawSprite((DrawSprite *)D_801BE8B0, x, y, gHudPaletteBase, gHudImageBase); /* a sprite record */
    else if (counter < -10) gHudBlinkTimer = 20;
}
