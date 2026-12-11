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
float PathRoadFractionEx(Racer *o, float *width, s32 *angle)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float t;
    float ref;
    float scale;
    TrackXZ *a = o->path->outerLeft;
    s32 to = o->pathPoint;
    s32 from = o->prevPathPoint;
    TrackXZ *b = o->path->outerRight;

    seg.x = a[to].x - a[from].x;
    seg.z = a[to].z - a[from].z;
    rel.x = o->pos.x - a[from].x;
    rel.z = o->pos.z - a[from].z;
    t = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = b[from].x - a[from].x;
    rel.z = b[from].z - a[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    scale = FloatRecipSafe(len * ref);
    t = t * len * scale;
    rel.x = b[to].x - b[from].x;
    rel.z = b[to].z - b[from].z;
    *angle = AngleAtan2Lerp((rel.x + seg.x) * 0.5f, (rel.z + seg.z) * 0.5f);
    scale = FloatRecipSafe(len);
    if (ref < 0.0f) {
        *width = -ref * scale;
    } else {
        *width = ref * scale;
    }
    return t;
}
