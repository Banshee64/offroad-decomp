/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[0x3C];
    s32 prevPathPoint;
    s32 pathPoint;
    u8 pad44[0x94 - 0x44];
    Vec3f angle;
    u8 padA0[0x2F4 - 0xA0];
} Racer; /* 0x2F4 bytes */

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2(float, float);

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from prevPathPoint to pathPoint (midpoints of the two edge
   lists) and racer->angle.y (2^32 units per turn). */
float RacerTrackHeadingDiff(Racer *racer)
{
    float d;

    gXformVertsPtr->x = ((gPathEdgeA[racer->pathPoint].x + gPathEdgeB[racer->pathPoint].x)
                     - (gPathEdgeA[racer->prevPathPoint].x + gPathEdgeB[racer->prevPathPoint].x)) * 0.5f;
    gXformVertsPtr->z = ((gPathEdgeA[racer->pathPoint].z + gPathEdgeB[racer->pathPoint].z)
                     - (gPathEdgeA[racer->prevPathPoint].z + gPathEdgeB[racer->prevPathPoint].z)) * 0.5f;
    d = AngleAtan2(gXformVertsPtr->x, gXformVertsPtr->z);
    d = (d - racer->angle.y) * 8.38190317e-08f;
    if (d < -180.0f) {
        d += 360.0f;
    }
    if (d > 180.0f) {
        d -= 360.0f;
    }
    return d;
}
