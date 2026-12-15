/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* Test point (x, z) against `shape` by its kind: flag 8 shapes via
   CollItemHeightYaw, flag 1 shapes relative to their origin via CollContactHeightLocal,
   the rest via CollContactHeightRot. Records the query in gCollNormalOut/gCollPointOut
   and the point in gCollProbeX/gCollProbeZ. */
float CollContactHeight(float x, float z, TrackItem *shape, float *key, float *pointOut)
{
    u32 flags = shape->flags;
    float result;
    SceneModel *model;

    gCollNormalOut = key;
    gCollPointOut = pointOut;
    if (flags & 8) {
        return CollItemHeightYaw(x, z, shape, key, pointOut, flags);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = shape->model;
        result = CollContactHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, key, pointOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollContactHeightRot(x, z, shape, key, pointOut, shape);
    }
    return result;
}
