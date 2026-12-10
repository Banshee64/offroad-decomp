/* kmc-flags: -g */
#include "offroad_scene.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2(float, float);

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from prevPathPoint to pathPoint (midpoints of the two edge
   lists) and racer->angle[1] (yaw, 2^32 units per turn). */
float RacerTrackHeadingDiff(Racer *racer)
{
    float d;

    gXformVertsPtr->x = ((gPathEdgeA[racer->pathPoint].x + gPathEdgeB[racer->pathPoint].x)
                     - (gPathEdgeA[racer->prevPathPoint].x + gPathEdgeB[racer->prevPathPoint].x)) * 0.5f;
    gXformVertsPtr->z = ((gPathEdgeA[racer->pathPoint].z + gPathEdgeB[racer->pathPoint].z)
                     - (gPathEdgeA[racer->prevPathPoint].z + gPathEdgeB[racer->prevPathPoint].z)) * 0.5f;
    d = AngleAtan2(gXformVertsPtr->x, gXformVertsPtr->z);
    d = (d - racer->angle[1]) * 8.38190317e-08f;
    if (d < -180.0f) {
        d += 360.0f;
    }
    if (d > 180.0f) {
        d -= 360.0f;
    }
    return d;
}
