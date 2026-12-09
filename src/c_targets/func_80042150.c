/* kmc-flags: -g */
#include "offroad_types.h"

extern float *gSinTablePtr; /* quarter-wave table */

/* Table lookup on bits 16..30 of `angle` (magnitude), negated for
   negative angles. */
float AngleSin(s32 angle)
{
    s32 i = angle << 1;
    float f;

    i >>= 17;
    i = (i < 0) ? -i : i;
    if (angle >= 0) {
        f = gSinTablePtr[i];
    } else {
        f = -gSinTablePtr[i];
    }
    return f;
}
