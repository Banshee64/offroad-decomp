/* kmc-flags: -g */
#include "offroad_types.h"

extern u32 gFullScreenQuad[], gMinRetraces, gScreenBlanked, gLinkDisabled;
extern void GfxDrawSprite(u32 *), func_80048330(void);

/* Clear the full 512x400 screen rectangle (twice, around the optional
   func_80048330 step) and raise the two done flags. The blit command is
   words 0-1, the four corners words 2-9. */
s32 GfxFullScreenQuad(void)
{
    gMinRetraces = 1;
    gFullScreenQuad[2] = 0;
    gFullScreenQuad[3] = 0;
    gFullScreenQuad[4] = 511;
    gFullScreenQuad[5] = 0;
    gFullScreenQuad[6] = 511;
    gFullScreenQuad[7] = 399;
    gFullScreenQuad[8] = 0;
    gFullScreenQuad[9] = 399;
    gFullScreenQuad[0] = 0;
    gFullScreenQuad[1] = 0;
    GfxDrawSprite(gFullScreenQuad);
    if (!gLinkDisabled) func_80048330();
    gFullScreenQuad[2] = 0;
    gFullScreenQuad[3] = 0;
    gFullScreenQuad[4] = 511;
    gFullScreenQuad[5] = 0;
    gFullScreenQuad[6] = 511;
    gFullScreenQuad[7] = 399;
    gFullScreenQuad[8] = 0;
    gFullScreenQuad[9] = 399;
    gFullScreenQuad[0] = 0;
    gFullScreenQuad[1] = 0;
    GfxDrawSprite(gFullScreenQuad);
    gScreenBlanked = 1;
    return 0;
}
