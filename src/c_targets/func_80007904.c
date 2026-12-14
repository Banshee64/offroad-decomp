/* kmc-flags: -g */
#include "offroad_types.h"

extern int gCountdownActive;

/* Stop the start countdown. */
void ClockStopCountdown(void) {
    gCountdownActive = 0;
}
