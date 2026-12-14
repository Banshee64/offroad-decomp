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
void CollContactHeightNoMesh(float x, float z, TrackItem *shape, s32 key, s32 pointOut)
{
    TrackItem *unset;
    u32 flags = unset->flags;
    SceneModel *model;

    gCollNormalOut = key;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        model = shape->model;
        CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, pointOut, shape, model);
    } else {
        CollContactHeightRot(x, z, shape, key, pointOut, shape);
    }
}
