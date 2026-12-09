/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern float gSinCosTmp;
extern float AngleSinCosLerp(s32, float *);

/* Rotation-only variant of MtxSetRotYTrans: fill the 3x3 part of a 3x4 matrix
   from the two components returned by AngleSinCosLerp. */
void MtxSetRotY(s32 angle, float *m)
{
    float a = AngleSinCosLerp(angle, &gSinCosTmp);
    float b = gSinCosTmp;
    float one = 1.0f;
    float zero = 0.0f;

    m[2] = a;
    m[1] = zero;
    m[4] = zero;
    m[6] = zero;
    m[8] = -a;
    m[9] = zero;
    m[0] = b;
    m[5] = one;
    m[10] = b;
}
