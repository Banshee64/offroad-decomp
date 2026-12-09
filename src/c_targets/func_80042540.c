/* kmc-flags: -g */
#include "offroad_types.h"

extern float gAsinTable[];

/* Clamp value to [-1, 1], scale to 1/256 steps and look the magnitude up in
   gAsinTable, keeping the sign. The negated test sets the retail branch sense. */
s32 AngleAsin(float value)
{
    s32 index;

    if (value > 1.0f) {
        value = 1.0f;
    }
    if (value < -1.0f) {
        value = -1.0f;
    }
    value *= 256.0f;
    index = value;
    if (!(value < 0.0f)) {
        return gAsinTable[index];
    }
    return -(s32)gAsinTable[-index];
}
