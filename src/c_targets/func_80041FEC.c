/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_types.h"
extern float gSinCosTmp;
extern float AngleSinCosLerp(s32, float *);

/* Rotation-only variant of MtxSetRotYTrans: fill the 3x3 part of a 3x4 matrix
   from the two components returned by AngleSinCosLerp. */
void MtxSetRotY(s32 angle, float *mtx)
{
    float sine = AngleSinCosLerp(angle, &gSinCosTmp);
    float cosine = gSinCosTmp;
    float one = 1.0f;
    float zero = 0.0f;

    mtx[2] = sine;
    mtx[1] = zero;
    mtx[4] = zero;
    mtx[6] = zero;
    mtx[8] = -sine;
    mtx[9] = zero;
    mtx[0] = cosine;
    mtx[5] = one;
    mtx[10] = cosine;
}
