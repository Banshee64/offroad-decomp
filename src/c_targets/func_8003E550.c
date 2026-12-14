/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightRot(float, float, TrackItem *, s32, TrackItem *);
extern void CollShapeHeightLocal(float, float, TrackItem *, s32, TrackItem *, SceneModel *);

/* Record the query point, then test it against shape: flag 1 shapes
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
void CollShapeHeight(float x, float z, TrackItem *shape, s32 normalOut)
{
    s32 flag = shape->flags;

    gCollNormalOut = normalOut;
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flag & 1) {
        SceneModel *model = shape->model;
        CollShapeHeightLocal(shape->pos.x - x, shape->pos.z - z, shape, normalOut, shape, model);
    } else {
        CollShapeHeightRot(x, z, shape, normalOut, shape);
    }
}
