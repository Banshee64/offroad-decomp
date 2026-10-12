/* kmc-flags: -g */
#include "offroad_types.h"

extern float *D_8007F668; /* quarter-wave table */

/* Table lookup on bits 16..30 of `angle` (magnitude), negated for
   negative angles. */
float func_80042150(s32 angle)
{
    s32 i = angle << 1;
    float f;

    i >>= 17;
    i = (i < 0) ? -i : i;
    if (angle >= 0) {
        f = D_8007F668[i];
    } else {
        f = -D_8007F668[i];
    }
    return f;
}
