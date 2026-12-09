/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u32 flags;
    u8 unk4[0x3C - 0x4];
    s32 from;
    s32 to;
    u8 unk44[0x70 - 0x44];
    float x;
    float unk74;
    float z;
} PathFollower;

extern Vec3f *gPathEdgeA;
extern Vec3f *gPathEdgeB;
extern float sqrtf(float);
extern float FloatRecipSafe(float);

/* Compare the follower's x/z offset from path node `from` (gPathEdgeA)
   with the matching gPathEdgeB node's offset, both as cross products
   against the from->to segment, giving a ratio clamped to [0, 1].
   Flag 0x4000 marks a negative ratio, 0x8000 one above 1. */
float PathRoadFraction(PathFollower *o)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float t;
    float ref;
    s32 from = o->from;
    s32 to = o->to;

    seg.x = gPathEdgeA[to].x - gPathEdgeA[from].x;
    seg.z = gPathEdgeA[to].z - gPathEdgeA[from].z;
    rel.x = o->x - gPathEdgeA[from].x;
    rel.z = o->z - gPathEdgeA[from].z;
    t = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = gPathEdgeB[from].x - gPathEdgeA[from].x;
    rel.z = gPathEdgeB[from].z - gPathEdgeA[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    t = t * len * FloatRecipSafe(len * ref);
    o->flags &= ~0xC000;
    if (t < 0.0f) {
        o->flags |= 0x4000;
        t = 0.0f;
    } else if (t > 1.0f) {
        o->flags |= 0x8000;
        t = 1.0f;
    }
    return t;
}
