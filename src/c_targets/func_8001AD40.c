/* kmc-flags: -g */
#include "offroad_racer.h"

/* Set racer flag 0x01000000 when steer, throttle and brake are all above
   0.95. */
void RacerCheckFullInput(Racer *racer)
{
    if (racer->steer > 0.95f && racer->throttle > 0.95f && racer->brake > 0.95f) {
        racer->flags |= 0x01000000;
    }
}
