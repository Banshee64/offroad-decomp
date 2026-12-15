/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeX;
extern float gCollProbeZ;

/* As CollShapeHeight, but flag 8 records go to CollShapeHeightMesh first. */
float CollShapeHeightAny(float x, float z, TrackItem *record, float *normalOut)
{
    s32 flags = record->flags;
    float result;
    SceneModel *model;

    gCollNormalOut = normalOut;
    if (flags & 8) {
        return CollShapeHeightMesh(x, z, record, normalOut, flags & 1);
    }
    gCollProbeX = x;
    gCollProbeZ = z;
    if (flags & 1) {
        model = record->model;
        result = CollShapeHeightLocal(record->pos.x - x, record->pos.z - z, record, normalOut, record, (float *)model); /* the model, read as words */
    } else {
        result = CollShapeHeightRot(x, z, record, normalOut, record);
    }
    return result;
}
