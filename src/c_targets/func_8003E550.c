/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* Record the query point, then test it against shape: flag 1 shapes
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
float CollShapeHeight(float x, float z, TrackItem *shape, float *normalOut)
{
    s32 flag = shape->flags;
    float result;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flag & 1) {
        SceneModel *model = shape->model;
        result = CollShapeHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, normalOut, shape, (float *)model); /* the model, read as words */
    } else {
        result = CollShapeHeightRot(x, z, shape, normalOut, shape);
    }
    return result;
}
