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

extern Vec3f *D_80095780;
extern Vec3f *D_8009040C;
extern float sqrtf(float);
extern float func_80042A30(float);

/* Compare the follower's x/z offset from path node `from` (D_80095780)
   with the matching D_8009040C node's offset, both as cross products
   against the from->to segment, giving a ratio clamped to [0, 1].
   Flag 0x4000 marks a negative ratio, 0x8000 one above 1. */
float func_800004C0(PathFollower *o)
{
    Vec3f seg;
    Vec3f rel;
    float len;
    float t;
    float ref;
    s32 from = o->from;
    s32 to = o->to;

    seg.x = D_80095780[to].x - D_80095780[from].x;
    seg.z = D_80095780[to].z - D_80095780[from].z;
    rel.x = o->x - D_80095780[from].x;
    rel.z = o->z - D_80095780[from].z;
    t = rel.z * seg.x - rel.x * seg.z;
    len = sqrtf(seg.x * seg.x + seg.z * seg.z);
    rel.x = D_8009040C[from].x - D_80095780[from].x;
    rel.z = D_8009040C[from].z - D_80095780[from].z;
    ref = rel.z * seg.x - rel.x * seg.z;
    t = t * len * func_80042A30(len * ref);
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
