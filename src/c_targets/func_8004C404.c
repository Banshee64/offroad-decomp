/* kmc-flags: -g */
/* Largest absolute Z coordinate in a packed XYZ array; empty input returns zero. */
#include "offroad_dma_matching.h"
float VecArrayMaxAbsZ(float *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points[2];
        if (value < 0.0f) value = -value;
        points += 3;
        if (maximum < value) maximum = value;
    }
    return maximum;
}
