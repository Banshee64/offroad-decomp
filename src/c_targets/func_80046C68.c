/* kmc-flags: -g */
#include "offroad_draw.h"

extern DrawBlit gFullScreenQuad;
extern u32 gMinRetraces, gScreenBlanked, gLinkDisabled;
extern void GfxDrawSprite(DrawBlit *), LinkSendStub(void);

/* Clear the full 512x400 screen rectangle (twice, around the optional
   LinkSendStub step) as a flat quad of colour 0 from palette address 0, and
   raise the two done flags. */
s32 GfxFullScreenQuad(void)
{
    gMinRetraces = 1;
    gFullScreenQuad.x0 = 0;
    gFullScreenQuad.y0 = 0;
    gFullScreenQuad.x1 = 511;
    gFullScreenQuad.y1 = 0;
    gFullScreenQuad.x2 = 511;
    gFullScreenQuad.y2 = 399;
    gFullScreenQuad.x3 = 0;
    gFullScreenQuad.y3 = 399;
    gFullScreenQuad.flags = 0;
    gFullScreenQuad.palette = 0;
    GfxDrawSprite(&gFullScreenQuad);
    if (!gLinkDisabled) LinkSendStub();
    gFullScreenQuad.x0 = 0;
    gFullScreenQuad.y0 = 0;
    gFullScreenQuad.x1 = 511;
    gFullScreenQuad.y1 = 0;
    gFullScreenQuad.x2 = 511;
    gFullScreenQuad.y2 = 399;
    gFullScreenQuad.x3 = 0;
    gFullScreenQuad.y3 = 399;
    gFullScreenQuad.flags = 0;
    gFullScreenQuad.palette = 0;
    GfxDrawSprite(&gFullScreenQuad);
    gScreenBlanked = 1;
    return 0;
}
