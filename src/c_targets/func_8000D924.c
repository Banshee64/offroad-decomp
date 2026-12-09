/* kmc-flags: -g */
#include "offroad_types.h"
extern float *gScratchMtx; /* 3x4 matrix */
typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f gCollVelDelta;
extern float gCollTmp4;
extern float gCollTmp5;
extern float FloatRecipSafe(float);

/* Project v and b onto the matrix's first and third columns and return the
   cross term (v.x b.z - v.z b.x) scaled by 0x4E22F983 / f(r^2). */
float ObjKnockSpinRate(float *v, float bx, float by, float bz, float r)
{
    float *m = gScratchMtx;

    gCollVelDelta.x = v[0] * m[0] + v[1] * m[4] + v[2] * m[8];
    gCollVelDelta.z = v[0] * m[2] + v[1] * m[6] + v[2] * m[10];
    gCollTmp4 = bx * m[0] + by * m[4] + bz * m[8];
    gCollTmp5 = bx * m[2] + by * m[6] + bz * m[10];
    return FloatRecipSafe(r * r) * 683565248.0f * (gCollVelDelta.x * gCollTmp5 - gCollVelDelta.z * gCollTmp4);
}
