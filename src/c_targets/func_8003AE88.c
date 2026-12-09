/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 gHudBlinkTimer, gFrameTicks;
extern u32 gHudPalette, gHudTexels, D_801BE8B0[];
extern void HudDrawSprite(void *, u32, u32, u32, u32);
void HudBlinkSprite(u32 x, u32 y)
{
    s32 counter = (u32)gHudBlinkTimer - (u32)gFrameTicks;
    gHudBlinkTimer = counter;
    if (counter > 0)
        HudDrawSprite(D_801BE8B0, x, y, gHudTexels, gHudPalette);
    else if (counter < -10) gHudBlinkTimer = 20;
}
