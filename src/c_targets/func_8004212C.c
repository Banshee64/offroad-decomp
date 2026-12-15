/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"


/* Cosine uses the sine lookup routine with a quarter-turn phase offset. */
float AngleCos(s32 angle) {
    float result;

    result = AngleSin(angle + 0x40000000U);
    return result;
}

