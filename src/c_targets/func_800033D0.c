/* kmc-flags: -g */
#include "offroad_types.h"

/* Damp the float at +0x20 by 0.8 while word 12 is clear; once its magnitude
   drops below 0.1, zero it and clear word 6. */
void RacerStopControlStep(s32 *object)
{
    if (object[12] == 0) {
        float v = ((float *)object)[8] * 0.8f;

        ((float *)object)[8] = v;
        if ((v < 0.0f ? -v : v) < 0.1f) {
            ((float *)object)[8] = 0.0f;
            object[6] = 0;
        }
    }
}
