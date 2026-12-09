/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gRaceTime, D_800962FC, D_80096300, gClockRunning, gClockFraction;

/* Clear five state words. */
void ClockClear(void)
{
    gRaceTime = 0;
    D_800962FC = 0;
    D_80096300 = 0;
    gClockRunning = 0;
    gClockFraction = 0;
}
