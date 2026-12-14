/* kmc-flags: -g */
#include "offroad_track.h"

typedef RacerVec3 Vec3f;

extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);

/* Locate the racer between its path's two outer edges on segment
   from->to: returns its offset from outerLeft as a fraction of the gap to
   outerRight, stores the gap width in *width and the heading of the segment
   (average of both edges, via AngleAtan2Lerp) in *angle. */
float PathRoadFractionEx(Racer *racer, float *width, s32 *angle)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float fraction;
    float ref;
    float scale;
    TrackXZ *left = racer->path->outerLeft;
    s32 to = racer->pathPoint;
    s32 from = racer->prevPathPoint;
    TrackXZ *right = racer->path->outerRight;

    seg.x = left[to].x - left[from].x;
    seg.z = left[to].z - left[from].z;
    rel.x = racer->pos.x - left[from].x;
    rel.z = racer->pos.z - left[from].z;
    fraction = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = right[from].x - left[from].x;
    rel.z = right[from].z - left[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    scale = FloatRecipSafe(len * ref);
    fraction = fraction * len * scale;
    rel.x = right[to].x - right[from].x;
    rel.z = right[to].z - right[from].z;
    *angle = AngleAtan2Lerp((rel.x + seg.x) * 0.5f, (rel.z + seg.z) * 0.5f);
    scale = FloatRecipSafe(len);
    if (ref < 0.0f) {
        *width = -ref * scale;
    } else {
        *width = ref * scale;
    }
    return fraction;
}
