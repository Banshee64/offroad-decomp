/* kmc-flags: -g */
#include "offroad_collision.h"

extern s32 gCollNormalOut;
extern float gCollProbeX;
extern float gCollProbeZ;
extern void CollShapeHeightMesh(float, float, TrackItem *, s32, s32);
extern void CollShapeHeightRot(float, float, TrackItem *, s32, TrackItem *);
extern void CollShapeHeightLocal(float, float, TrackItem *, s32, TrackItem *, SceneModel *);

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
void CollShapeHeightAny(float x, float z, TrackItem *record, s32 normalOut)
{
    s32 flags = record->flags;
    SceneModel *model;

    gCollNormalOut = normalOut;
    if (flags & 8) {
        CollShapeHeightMesh(x, z, record, normalOut, flags & 1);
        return;
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = record->model;
        CollShapeHeightLocal(record->pos.x - x, record->pos.z - z, record, normalOut, record, model);
    } else {
        CollShapeHeightRot(x, z, record, normalOut, record);
    }
}
