/* Full-screen quad and frame counters (0x80046C60-0x80046D80).
 * One retail object: a pad word follows it. */
/* module: 0x80046C60 0x80046D80 */
/* kmc-flags: -g */
#include "offroad_draw.h"
#include "offroad_race.h"
#include "offroad_types.h"

extern DrawBlit gFullScreenQuad;
extern void LinkSendStub(void);
extern s32 gRetraceCount;
extern s32 gFrameCounterUnused;

/* Empty stub; no callers or pointers found. */
void FrameResetUnused1(void)
{
}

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

/* Zero the retrace and frame-tick counters, gFrameCounterUnused and gScreenBlanked; returns 0. */
s32 FrameCountersReset(void) {
    gRetraceCount = 0;
    gFrameCounterUnused = 0;
    gFrameTicks = 0;
    gFrameTicksMax = 0;
    gScreenBlanked = 0;
    return 0;
}
