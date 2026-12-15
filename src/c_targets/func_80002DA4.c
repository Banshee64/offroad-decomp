/* kmc-flags: -g */
#include "offroad_racer.h"

/* Per-frame AI driving: gears, steering, lane choice, place bits, throttle. */
void AiControl(Racer *racer)
{
    AiAutoShift(racer, (RacerControls *)&racer->steer);
    AiSteer(racer);
    AiPickLane(racer);
    AiUpdatePlaceBits(racer);
    AiThrottle(racer);
}
