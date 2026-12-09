/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);

void RacerVelTowardPath(u8 *object)
{
    s32 index = *(s32 *)(object + 0x40) + 3;

    gXformVertsPtr->x = (gPathEdgeA[index].x + gPathEdgeB[index].x) * 0.5f - *(float *)(object + 0x70);
    gXformVertsPtr->z = (gPathEdgeA[index].z + gPathEdgeB[index].z) * 0.5f - *(float *)(object + 0x78);
    *(float *)(object + 0x7C) = AngleSinCosLerp(AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z), (float *)(object + 0x84)) * 31.288889f;
    *(float *)(object + 0x84) *= 31.288889f;
}
