/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern volatile s32 gRetraceCount, gFrameTicks, gFrameTicksMax, gMinRetraces;
extern volatile s32 D_8009639C; /* write-only: set to 1 at every frame end, never read */
extern volatile u32 gFrameCount, gFrameParity;
extern void GfxBeginFrame(s32), PadUpdateControls(void), PadRaceViewRadioButtons(void);
extern void TaskRunAll(void), PadStartRead(void), TextFlushBatch(void);
extern s32 GfxWaitIdle(s32);
extern void GfxEndList(void), FrameEndStub(void);

/* Frame function without a 3D scene: run the tasks and pads, flush the text
 * batch, wait for at least gMinRetraces retraces, end the display list and
 * flip the frame parity. */
void FrameNoScene(void)
{
    s32 elapsed = gRetraceCount;
    gRetraceCount = 0;
    gFrameTicks = elapsed;
    GfxBeginFrame(0);
    {
        s32 current = gFrameTicks;
        s32 maximum = gFrameTicksMax;
        if ((s32)((u32)current - (u32)maximum) > 0) gFrameTicksMax = current;
    }
    PadUpdateControls();
    PadRaceViewRadioButtons();
    TaskRunAll();
    PadStartRead();
    TextFlushBatch();
    GfxWaitIdle(0);
    {
        s32 now = gRetraceCount;
        s32 limit = gMinRetraces;
        if (now < limit) {
            do { now = gRetraceCount; } while (now < limit);
        }
    }
    GfxEndList();
    D_8009639C = 1;
    FrameEndStub();
    {
        u32 frames = gFrameCount;
        u32 parity = gFrameParity;
        gFrameCount = frames + 1;
        gFrameParity = parity ^ 1;
    }
}
