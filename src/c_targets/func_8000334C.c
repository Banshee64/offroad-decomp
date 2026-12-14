/* kmc-flags: -g */
#include "offroad_types.h"
extern void RacerStopControlStep(void);

/* Stop the racer (word view of Racer): first gear (flag 0x400 if it changes),
   throttle 0, full brake, steer full toward the road centre from roadPos, then
   140 frames later RacerStopControlStep straightens the wheel. */
void RacerStopControl(s32 *racer)
{
    float *floats = (float *)racer;

    if (racer[11] != 1) {
        racer[0] |= 0x400;
    }
    racer[11] = 1;
    racer[9] = 0;
    floats[10] = 1.0f;
    if (floats[23] < 0.5f) {
        floats[8] = 1.0f;
    } else {
        floats[8] = -1.0f;
    }
    racer[12] = 140;
    racer[6] = (s32)RacerStopControlStep;
}
