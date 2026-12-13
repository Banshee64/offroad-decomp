/* kmc-flags: -g */
#include "offroad_race.h"
extern RaceTime gRaceTime;
extern s32 gClockRunning, gClockFraction;

/* Clear five state words. */
void ClockClear(void)
{
    gRaceTime.minutes = 0;
    gRaceTime.seconds = 0;
    gRaceTime.hundredths = 0;
    gClockRunning = 0;
    gClockFraction = 0;
}
