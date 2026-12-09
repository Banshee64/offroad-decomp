/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 D_800903D8, gFrameTicks;
extern u32 D_800CF618, D_800928E0, D_801BE8B0[];
extern void HudDrawSprite(void *, u32, u32, u32, u32);
void HudBlinkSprite(u32 x, u32 y)
{
    s32 counter = (u32)D_800903D8 - (u32)gFrameTicks;
    D_800903D8 = counter;
    if (counter > 0)
        HudDrawSprite(D_801BE8B0, x, y, D_800928E0, D_800CF618);
    else if (counter < -10) D_800903D8 = 20;
}
