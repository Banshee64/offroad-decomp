/* kmc-flags: -g */
#include "offroad_types.h"

/* Grow the floats at +0x24 and +0x2C by a tenth of factor. */
void func_8004B4CC(u8 *record, float factor)
{
    float scale = factor * 0.1f;
    float *v = (float *)record;

    v[9] = scale * v[9] + v[9];
    v[11] = scale * v[11] + v[11];
}
