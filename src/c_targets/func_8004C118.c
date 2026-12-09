/* kmc-flags: -g */
#include "offroad_types.h"

/* Move three floats 0.1 toward zero (values within 0.1 are left alone). */
void Vec3StepToZero(float *v)
{
    u32 i;

    for (i = 0; i < 3; i++) {
        if (v[i] > 0.1f) {
            v[i] -= 0.1f;
        } else if (v[i] < -0.1f) {
            v[i] += 0.1f;
        }
    }
}
