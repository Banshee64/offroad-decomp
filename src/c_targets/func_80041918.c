/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_race.h"
extern volatile s32 gPausePlayer;
extern volatile s32 gRetraceCount;
extern void ClockTick(void);

/* Retrace callback: tick the race clock unless paused, count the retrace,
 * and drop gMinRetraces back to 2 when it reached 5 or more. */
void RetraceCallback(void)
{
    if (!gPausePlayer) ClockTick();
    {
        u32 ticks = gRetraceCount;
        u32 limit = gMinRetraces;
        gRetraceCount = ticks + 1;
        (void)gRetraceCount;
        if (limit >= 5) gMinRetraces = 2;
    }
}
