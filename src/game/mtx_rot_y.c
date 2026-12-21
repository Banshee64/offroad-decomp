/* Y-rotation matrices (0x80041F50-0x80042074).
 * One retail object: a pad word follows it. */
/* module: 0x80041F50 0x80042074 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_draw.h"

extern float gSinCosTmp;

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
