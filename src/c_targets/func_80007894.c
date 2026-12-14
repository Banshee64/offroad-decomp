/* kmc-flags: -g */
#include "offroad_types.h"

extern int gClockRunning;

/* Stop the race clock. */
void ClockStop(void) {
    gClockRunning = 0;
}
