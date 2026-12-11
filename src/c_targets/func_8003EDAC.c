/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollItemHeightYaw(float, float, TrackItem *, s32, s32, u32);
extern void CollContactHeightLocal(float, float, TrackItem *, s32, s32, TrackItem *, SceneModel *);
extern void CollContactHeightRot(float, float, TrackItem *, s32, s32, TrackItem *);

/* Test point (x, z) against `shape` by its kind: flag 8 shapes via
   CollItemHeightYaw, flag 1 shapes relative to their origin via CollContactHeightLocal,
   the rest via CollContactHeightRot. Records the query in gCollNormalOut/gCollPointOut
   and the point in gCollProbeX/gCollProbeZ. */
void CollContactHeight(float x, float z, TrackItem *shape, s32 key, s32 arg4)
{
    u32 flags = shape->flags;
    SceneModel *n;

    gCollNormalOut = key;
    gCollPointOut = arg4;
    if (flags & 8) {
        CollItemHeightYaw(x, z, shape, key, arg4, flags);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        n = shape->model;
        CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, arg4, shape, n);
    } else {
        CollContactHeightRot(x, z, shape, key, arg4, shape);
    }
}
