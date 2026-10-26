/* kmc-flags: -g */
#include "offroad_types.h"

extern float func_80042150(u32 angle);

/* Cosine uses the sine lookup routine with a quarter-turn phase offset. */
float func_8004212C(u32 angle) {
    float result;

    result = func_80042150(angle + 0x40000000U);
    return result;
}

