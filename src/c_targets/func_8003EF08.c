/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* Like CollContactHeight without the flag-8 case. Note: retail reads the
   flags through a pointer that is never initialised (it uses whatever is
   in v0 on entry); `unset` reproduces that. */
float CollContactHeightNoMesh(float x, float z, TrackItem *shape, float *key, float *pointOut)
{
    TrackItem *unset;
    float result;
    u32 flags = unset->flags;
    SceneModel *model;

    gCollNormalOut = key;
    gCollProbeX = x;
    gCollProbeZ = z;
    gCollPointOut = pointOut;
    if (flags & 1) {
        model = shape->model;
        result = CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, pointOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollContactHeightRot(x, z, shape, key, pointOut, shape);
    }
    return result;
}
