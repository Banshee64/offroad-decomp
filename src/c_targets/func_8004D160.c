/* kmc-flags: -g */
#include "offroad_draw.h"
extern DrawBlit *gFullScreenSprite;
extern void GfxDrawSprite(DrawBlit *);
/* Draw gFullScreenSprite over the whole 512x400 screen. */
void SpriteDrawFullScreen(void)
{
    DrawBlit *state = gFullScreenSprite;
    state->x2 = 0x1ff;
    state->x1 = 0x1ff;
    state->x0 = 0;
    state->y0 = 0;
    state->y1 = 0;
    state->x3 = 0;
    state->palette = 0;
    state->y3 = 0x18f;
    state->y2 = 0x18f;
    state->flags = 0;
    GfxDrawSprite(state);
}
