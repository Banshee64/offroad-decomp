/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"
extern s32 gCountdownActive;
extern void ClockClear(void);

/* Store timeLeft in gRaceTimeLeft, zero gCountdownActive, then clear the shared state words. */
void ClockResetTime(s32 timeLeft)
{
    gRaceTimeLeft = timeLeft;
    gCountdownActive = 0;
    ClockClear();
}
