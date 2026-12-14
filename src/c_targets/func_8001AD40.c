/* kmc-flags: -g */
#include "offroad_types.h"

/* Set racer flag 0x01000000 when steer, throttle and brake (words 0x20/0x24/0x28 of
   the Racer) are all above 0.95. */
void RacerCheckFullInput(u32 *racer)
{
    float *floats = (float *)racer;

    if (floats[8] > 0.95f && floats[9] > 0.95f && floats[10] > 0.95f) {
        racer[0] |= 0x01000000;
    }
}
