/* kmc-flags: -g */
#include "offroad_types.h"

/* Move three floats 0.1 toward zero (values within 0.1 are left alone). */
void Vec3StepToZero(float *vec)
{
    u32 i;

    for (i = 0; i < 3; i++) {
        if (vec[i] > 0.1f) {
            vec[i] -= 0.1f;
        } else if (vec[i] < -0.1f) {
            vec[i] += 0.1f;
        }
    }
}
