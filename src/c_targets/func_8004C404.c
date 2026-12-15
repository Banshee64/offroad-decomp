/* kmc-flags: -g */
/* Largest absolute Z coordinate in a packed XYZ array; empty input returns zero. */
#include "offroad_racer.h"
float VecArrayMaxAbsZ(RacerVec3 *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points->z;
        if (value < 0.0f) value = -value;
        points++;
        if (maximum < value) maximum = value;
    }
    return maximum;
}
