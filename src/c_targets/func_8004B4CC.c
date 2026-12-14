/* kmc-flags: -g */
#include "offroad_types.h"

/* Grow a task context's x and z spin rates (+0x24, +0x2C) by factor / 10. */
void ObjSpinBoost(u8 *record, float factor)
{
    float scale = factor * 0.1f;
    float *spin = (float *)record;

    spin[9] = scale * spin[9] + spin[9];
    spin[11] = scale * spin[11] + spin[11];
}
