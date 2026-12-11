/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern s32 gCollPointOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollContactHeightLocal(float, float, TrackItem *, s32, s32, TrackItem *, SceneModel *);
extern void CollContactHeightRot(float, float, TrackItem *, s32, s32, TrackItem *);

/* Like CollContactHeight without the flag-8 case. Note: retail reads the
   flags through a pointer that is never initialised (it uses whatever is
   in v0 on entry); `unset` reproduces that. */
void CollContactHeightNoMesh(float x, float z, TrackItem *shape, s32 key, s32 arg4)
{
    TrackItem *unset;
    u32 flags = unset->flags;
    SceneModel *n;

    gCollNormalOut = key;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = arg4;
    if (flags & 1) {
        n = shape->model;
        CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, arg4, shape, n);
    } else {
        CollContactHeightRot(x, z, shape, key, arg4, shape);
    }
}
