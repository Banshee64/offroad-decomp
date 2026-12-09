/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gClockRunning;

/* Set the flag that ClockClear clears. No callers or pointers found. */
void ClockStart(void)
{
    gClockRunning = 1;
}
