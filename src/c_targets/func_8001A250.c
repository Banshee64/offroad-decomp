/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern Vec3f *gXformVertsPtr;
extern s32 AngleAtan2(float, float);

/* Heading difference in degrees (wrapped to [-180, 180]) between the
   direction from point word 15 to point word 16 (midpoints of the two point
   lists) and the object's angle at float 38 (2^32 units per turn). */
float RacerTrackHeadingDiff(u8 *object)
{
    float d;

    gXformVertsPtr->x = ((gPathEdgeA[*(s32 *)(object + 0x40)].x + gPathEdgeB[*(s32 *)(object + 0x40)].x)
                     - (gPathEdgeA[*(s32 *)(object + 0x3C)].x + gPathEdgeB[*(s32 *)(object + 0x3C)].x)) * 0.5f;
    gXformVertsPtr->z = ((gPathEdgeA[*(s32 *)(object + 0x40)].z + gPathEdgeB[*(s32 *)(object + 0x40)].z)
                     - (gPathEdgeA[*(s32 *)(object + 0x3C)].z + gPathEdgeB[*(s32 *)(object + 0x3C)].z)) * 0.5f;
    d = AngleAtan2(gXformVertsPtr->x, gXformVertsPtr->z);
    d = (d - *(float *)(object + 0x98)) * 8.38190317e-08f;
    if (d < -180.0f) {
        d += 360.0f;
    }
    if (d > 180.0f) {
        d -= 360.0f;
    }
    return d;
}
