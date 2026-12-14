/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gFullScreenSprite;
extern void GfxDrawSprite(u32 *);
/* Draw gFullScreenSprite over the whole 512x400 screen. */
void SpriteDrawFullScreen(void)
{
    u32 *state = gFullScreenSprite;
    state[6] = 0x1ff;
    state[4] = 0x1ff;
    state[2] = 0;
    state[3] = 0;
    state[5] = 0;
    state[8] = 0;
    state[1] = 0;
    state[9] = 0x18f;
    state[7] = 0x18f;
    state[0] = 0;
    GfxDrawSprite(state);
}
