/* kmc-flags: -g */
/* Largest absolute X coordinate in a packed XYZ array; empty input returns zero. */
#include "offroad_dma_matching.h"
float VecArrayMaxAbsX(float *points, s32 count)
{
    float maximum = 0.0f;
    s32 i;
    for (i = 0; i < count; i++) {
        float value = points[0];
        if (value < 0.0f) value = -value;
        points += 3;
        if (maximum < value) maximum = value;
    }
    return maximum;
}
