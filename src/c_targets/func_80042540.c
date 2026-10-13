/* kmc-flags: -g */
#include "offroad_types.h"

extern float D_8007EE5C[];

/* Clamp value to [-1, 1], scale to 1/256 steps and look the magnitude up in
   D_8007EE5C, keeping the sign. The negated test sets the retail branch sense. */
s32 func_80042540(float value)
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
        return D_8007EE5C[index];
    }
    return -(s32)D_8007EE5C[-index];
}
