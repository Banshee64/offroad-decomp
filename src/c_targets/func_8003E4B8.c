/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightMesh(float, float, TrackItem *, s32, s32);
extern void CollShapeHeightRot(float, float, TrackItem *, s32, TrackItem *);
extern void CollShapeHeightLocal(float, float, TrackItem *, s32, TrackItem *, SceneModel *);

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
void CollShapeHeightAny(float x, float y, TrackItem *record, s32 d)
{
    s32 flags = record->flags;
    SceneModel *n;

    gCollNormalOut = d;
    if (flags & 8) {
        CollShapeHeightMesh(x, y, record, d, flags & 1);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = y;
    if (flags & 1) {
        n = record->model;
        CollShapeHeightLocal(record->pos.x - x, record->pos.z - y, record, d, record, n);
    } else {
        CollShapeHeightRot(x, y, record, d, record);
    }
}
