/* kmc-flags: -g */
#include "offroad_types.h"
extern float gSinCosTmp;
extern float AngleSinCosLerp(s32, float *);

/* Fill a 3x4 matrix: rotation by angle about the second axis (components from
   AngleSinCosLerp, the second returned through gSinCosTmp) plus translation.
   One float carries position[0], 1.0 and position[2], and sine is negated in
   place, as retail allocates them. */
void MtxSetRotYTrans(float *position, s32 angle, float *mtx)
{
    float sine = AngleSinCosLerp(angle, &gSinCosTmp);
    float cosine = gSinCosTmp;
    float zero = 0.0f;
    float x;
    float y;

    mtx[1] = zero;
    mtx[0] = cosine;
    x = position[0];
    y = position[1];
    mtx[3] = x;
    x = 1.0f;
    mtx[2] = sine;
    sine = -sine;
    mtx[4] = zero;
    mtx[6] = zero;
    mtx[9] = zero;
    mtx[8] = sine;
    mtx[7] = y;
    mtx[5] = x;
    x = position[2];
    mtx[10] = cosine;
    mtx[11] = x;
}
