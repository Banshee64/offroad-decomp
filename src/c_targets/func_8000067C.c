/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, z;
} Vec2f;

typedef struct {
    u8 unk0[0x34];
    Vec2f *pathA;
    Vec2f *pathB;
} Track;

typedef struct {
    u8 unk0[0x38];
    Track *track;
    s32 from;
    s32 to;
    u8 unk44[0x70 - 0x44];
    float x;
    float unk74;
    float z;
} PathFollower;

extern float sqrtf(float);
extern float FloatRecipSafe(float);
extern s32 AngleAtan2Lerp(float, float);

/* Locate the follower between the track's two edge paths on segment
   from->to: returns its offset from pathA as a fraction of the gap to
   pathB, stores the gap width in *width and the heading of the segment
   (average of both edges, via AngleAtan2Lerp) in *angle. */
float PathRoadFractionEx(PathFollower *o, float *width, s32 *angle)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float t;
    float ref;
    float scale;
    Vec2f *a = o->track->pathA;
    s32 to = o->to;
    s32 from = o->from;
    Vec2f *b = o->track->pathB;

    seg.x = a[to].x - a[from].x;
    seg.z = a[to].z - a[from].z;
    rel.x = o->x - a[from].x;
    rel.z = o->z - a[from].z;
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
