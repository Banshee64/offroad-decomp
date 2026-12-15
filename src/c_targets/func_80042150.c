/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

extern float *gSinTablePtr; /* quarter-wave table */

/* Table lookup on bits 16..30 of `angle` (magnitude), negated for
   negative angles. */
float AngleSin(s32 angle)
{
    s32 i = angle << 1;
    float sine;

    i >>= 17;
    i = (i < 0) ? -i : i;
    if (angle >= 0) {
        sine = gSinTablePtr[i];
    } else {
        sine = -gSinTablePtr[i];
    }
    return sine;
}
