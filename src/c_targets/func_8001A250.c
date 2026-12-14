/* kmc-flags: -g */
#include "offroad_scene.h"

extern RacerVec3 *gPathEdgeA;
extern RacerVec3 *gPathEdgeB;
extern RacerVec3 *gXformVertsPtr;
extern s32 AngleAtan2(float, float);

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from prevPathPoint to pathPoint (midpoints of the two edge
   lists) and racer->angle[1] (yaw, 2^32 units per turn). */
float RacerTrackHeadingDiff(Racer *racer)
{
    float diff;

    gXformVertsPtr->x = ((gPathEdgeA[racer->pathPoint].x + gPathEdgeB[racer->pathPoint].x)
                     - (gPathEdgeA[racer->prevPathPoint].x + gPathEdgeB[racer->prevPathPoint].x)) * 0.5f;
    gXformVertsPtr->z = ((gPathEdgeA[racer->pathPoint].z + gPathEdgeB[racer->pathPoint].z)
                     - (gPathEdgeA[racer->prevPathPoint].z + gPathEdgeB[racer->prevPathPoint].z)) * 0.5f;
    diff = AngleAtan2(gXformVertsPtr->x, gXformVertsPtr->z);
    diff = (diff - racer->angle[1]) * 8.38190317e-08f;
    if (diff < -180.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    return diff;
}
