/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightRot(float, float, TrackItem *, s32, TrackItem *);
extern void CollShapeHeightLocal(float, float, TrackItem *, s32, TrackItem *, SceneModel *);

/* Record the query point, then test it against shape: flag 1 shapes
   relative to their origin via CollShapeHeightLocal, the rest via CollShapeHeightRot. */
void CollShapeHeight(float x, float y, TrackItem *shape, s32 d)
{
    s32 flag = shape->flags;

    gCollNormalOut = d;
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flag & 1) {
        SceneModel *n = shape->model;
        CollShapeHeightLocal(shape->pos.x - x, shape->pos.z - y, shape, d, shape, n);
    } else {
        CollShapeHeightRot(x, y, shape, d, shape);
    }
}
