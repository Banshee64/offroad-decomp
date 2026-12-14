/* kmc-flags: -g */
#include "offroad_track.h"

typedef RacerVec3 Vec3f;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern float sqrtf(float);
extern float FloatRecipSafe(float);

/* Compare the racer's x/z offset from path point `from` (gPathEdgeA)
   with the matching gPathEdgeB node's offset, both as cross products
   against the from->to segment, giving a ratio clamped to [0, 1].
   Flag 0x4000 marks a negative ratio, 0x8000 one above 1. */
float PathRoadFraction(Racer *racer)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float fraction;
    float ref;
    s32 from = racer->prevPathPoint;
    s32 to = racer->pathPoint;

    seg.x = gPathEdgeA[to].x - gPathEdgeA[from].x;
    seg.z = gPathEdgeA[to].z - gPathEdgeA[from].z;
    rel.x = racer->pos.x - gPathEdgeA[from].x;
    rel.z = racer->pos.z - gPathEdgeA[from].z;
    fraction = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = gPathEdgeB[from].x - gPathEdgeA[from].x;
    rel.z = gPathEdgeB[from].z - gPathEdgeA[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    fraction = fraction * len * FloatRecipSafe(len * ref);
    racer->flags &= ~0xC000;
    if (fraction < 0.0f) {
        racer->flags |= 0x4000;
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        racer->flags |= 0x8000;
        fraction = 1.0f;
    }
    return fraction;
}
