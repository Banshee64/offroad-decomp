/* kmc-flags: -g */
#include "offroad_types.h"

extern float AngleSinCosLerp(s32, float *);

/* Rotate an integer vector by the three-angle basis and truncate with a bias. */
void VecRotEulerInt(s32 *output, s32 *vector, s32 *angles)
{
    float mtx[3][4];
    float cx, cy, cz;
    float sx, sy, sz;

    sx = AngleSinCosLerp(angles[0], &cx);
    sy = AngleSinCosLerp(angles[1], &cy);
    sz = AngleSinCosLerp(angles[2], &cz);
    mtx[0][0] = cy * cz + sy * sx * sz;
    mtx[0][1] = cy * sz - sy * sx * cz;
    mtx[0][2] = sy * cx;
    mtx[1][0] = -(cx * sz);
    mtx[1][1] = cx * cz;
    mtx[1][2] = sx;
    mtx[2][0] = cy * sx * sz - sy * cz;
    mtx[2][1] = -(sy * sz) - cy * sx * cz;
    mtx[2][2] = cy * cx;
    output[0] = vector[0] * mtx[0][0] + vector[1] * mtx[0][1] + vector[2] * mtx[0][2] + 0.01f;
    output[1] = vector[0] * mtx[1][0] + vector[1] * mtx[1][1] + vector[2] * mtx[1][2] + 0.01f;
    output[2] = vector[0] * mtx[2][0] + vector[1] * mtx[2][1] + vector[2] * mtx[2][2] + 0.01f;
}
