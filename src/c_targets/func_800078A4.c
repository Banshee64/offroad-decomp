/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 gRaceTimeLeft;
extern s32 gCountdownActive;
extern void ClockClear(void);

/* Store a new value in gRaceTimeLeft, zero gCountdownActive, then clear the shared state words. */
void ClockResetTime(u32 value)
{
    gRaceTimeLeft = value;
    gCountdownActive = 0;
    ClockClear();
}
