/* kmc-flags: -g */
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2Lerp(float, float);
extern float AngleSinCosLerp(s32, float *);

void RacerVelTowardPath(Racer *racer)
{
    s32 index = racer->pathPoint + 3;

    gXformVertsPtr->x = (gPathEdgeA[index].x + gPathEdgeB[index].x) * 0.5f - racer->pos.x;
    gXformVertsPtr->z = (gPathEdgeA[index].z + gPathEdgeB[index].z) * 0.5f - racer->pos.z;
    racer->vel.x = AngleSinCosLerp(AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z), &racer->vel.z) * 31.288889f;
    racer->vel.z *= 31.288889f;
}
