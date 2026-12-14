/* kmc-flags: -g */
#include "offroad_racer.h"
extern float *gScratchMtx; /* 3x4 matrix */

extern RacerVec3 gCollVelDelta;
extern float gCollTmp4;
extern float gCollTmp5;
extern float FloatRecipSafe(float);

/* Project the knock velocity vel and the offset (bx, by, bz) onto gScratchMtx's
   first and third columns and return the cross term (vel.x bz - vel.z bx)
   scaled by 6.8356525e8 / radius^2: the spin rate of a knocked object. */
float ObjKnockSpinRate(float *vel, float bx, float by, float bz, float radius)
{
    float *mtx = gScratchMtx;

    gCollVelDelta.x = vel[0] * mtx[0] + vel[1] * mtx[4] + vel[2] * mtx[8];
    gCollVelDelta.z = vel[0] * mtx[2] + vel[1] * mtx[6] + vel[2] * mtx[10];
    gCollTmp4 = bx * mtx[0] + by * mtx[4] + bz * mtx[8];
    gCollTmp5 = bx * mtx[2] + by * mtx[6] + bz * mtx[10];
    return FloatRecipSafe(radius * radius) * 683565248.0f * (gCollVelDelta.x * gCollTmp5 - gCollVelDelta.z * gCollTmp4);
}
