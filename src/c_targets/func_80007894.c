/* kmc-flags: -g */
#include "offroad_types.h"

extern int gClockRunning;

void ClockStop(void) {
    gClockRunning = 0;
}
