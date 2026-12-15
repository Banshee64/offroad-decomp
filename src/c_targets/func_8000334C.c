/* kmc-flags: -g */
#include "offroad_racer.h"

/* Stop the racer: first gear (flag 0x400 if it changes), throttle 0, full
   brake, steer full toward the road centre from roadPos, then 140 frames
   later RacerStopControlStep straightens the wheel. */
void RacerStopControl(Racer *racer)
{
    if (racer->gear != 1) {
        racer->flags |= 0x400;
    }
    racer->gear = 1;
    racer->throttle = 0;
    racer->brake = 1.0f;
    if (racer->roadPos < 0.5f) {
        racer->steer = 1.0f;
    } else {
        racer->steer = -1.0f;
    }
    racer->controlTimer = 140;
    racer->controlFunc = RacerStopControlStep;
}
