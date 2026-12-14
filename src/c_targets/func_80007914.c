/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern int gClockRunning, gCountdownActive;

/* Start the countdown and the race clock. */
void ClockStartCountdown(void) {
    gCountdownActive = 1;
    gClockRunning = 1;
}
