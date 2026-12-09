/* kmc-flags: -g */
#include "offroad_types.h"
extern float gSinCosTmp;
extern float AngleSinCosLerp(s32, float *);

/* Fill a 3x4 matrix: rotation by angle about the second axis (components from
   AngleSinCosLerp, the second returned through gSinCosTmp) plus translation.
   One float carries position[0], 1.0 and position[2], and a is negated in
   place, as retail allocates them. */
void MtxSetRotYTrans(float *position, s32 angle, float *m)
{
    float a = AngleSinCosLerp(angle, &gSinCosTmp);
    float b = gSinCosTmp;
    float zero = 0.0f;
    float x;
    float y;

    m[1] = zero;
    m[0] = b;
    x = position[0];
    y = position[1];
    m[3] = x;
    x = 1.0f;
    m[2] = a;
    a = -a;
    m[4] = zero;
    m[6] = zero;
    m[9] = zero;
    m[8] = a;
    m[7] = y;
    m[5] = x;
    x = position[2];
    m[10] = b;
    m[11] = x;
}
