/* kmc-flags: -g */
#include "offroad_types.h"

extern float AngleSin(u32 angle);

/* Cosine uses the sine lookup routine with a quarter-turn phase offset. */
float AngleCos(u32 angle) {
    float result;

    result = AngleSin(angle + 0x40000000U);
    return result;
}

