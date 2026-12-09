/* kmc-flags: -g */
#include "offroad_types.h"

extern int gCountdownActive;

void ClockStopCountdown(void) {
    gCountdownActive = 0;
}
