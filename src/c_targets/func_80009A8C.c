/* kmc-flags: -g */
#include "offroad_types.h"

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
    u8 unk44[0x5C - 0x44];
    float side;
} PathFollower;

extern float gCollProposedPos;
extern float D_80096318;
extern float gCollRadius;
extern float D_800880E0;
extern float sqrtf(float);
extern float FloatRecipSafe(float);

/* Pick the follower's path (pathA when field 0x5C < 0.5, else pathB),
   store the unit direction of segment from->to in `dir`, its normal in
   `normal` (sign depending on the path) and the offset from node `from`
   to (gCollProposedPos, D_80096318) in `offset`. Returns 0 when that point lies
   more than gCollRadius along the normal (distance kept in D_800880E0),
   else 2. */
s32 TrackEdgeTest(PathFollower *o, Vec2f **pathOut, Vec2f *offset, Vec2f *dir, Vec2f *normal)
{
    Vec2f *path;
    float inv;

    if (o->side < 0.5f) {
        path = o->track->pathA;
    } else {
        path = o->track->pathB;
    }
    *pathOut = path;
    dir->x = path[o->to].x - path[o->from].x;
    dir->z = path[o->to].z - path[o->from].z;
    inv = FloatRecipSafe(sqrtf(dir->x * dir->x + dir->z * dir->z));
    dir->x *= inv;
    dir->z *= inv;
    if (path == o->track->pathA) {
        normal->x = dir->z;
        normal->z = -dir->x;
    } else {
        normal->x = -dir->z;
        normal->z = dir->x;
    }
    offset->x = gCollProposedPos - path[o->from].x;
    offset->z = D_80096318 - path[o->from].z;
    D_800880E0 = normal->x * offset->x + normal->z * offset->z;
    if (gCollRadius < D_800880E0) {
        return 0;
    }
    return 2;
}
