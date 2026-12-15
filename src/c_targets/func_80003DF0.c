/* kmc-flags: -g */
#include "offroad_scene.h"
#include "offroad_draw.h"

extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;

/* Point the racer's velocity (speed 31.29) at the road centre three path points
   ahead. gXformVertsPtr is borrowed as scratch for the offset. */
void RacerVelTowardPath(Racer *racer)
{
    s32 index = racer->pathPoint + 3;

    gXformVertsPtr->x = (gPathEdgeA[index].x + gPathEdgeB[index].x) * 0.5f - racer->pos.x;
    gXformVertsPtr->z = (gPathEdgeA[index].z + gPathEdgeB[index].z) * 0.5f - racer->pos.z;
    racer->vel.x = AngleSinCosLerp(AngleAtan2Lerp(gXformVertsPtr->x, gXformVertsPtr->z), &racer->vel.z) * 31.288889f;
    racer->vel.z *= 31.288889f;
}
