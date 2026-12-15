/* kmc-flags: -g */
#include "offroad_collision.h"
#include "offroad_draw.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;

/* Rotate the probe offset (gCollProbeX/Z - object->pos) into the object's
 * frame by its yaw (sin/cos kept in gCollShapeSin/Cos) and pass it to
 * CollShapeHeightLocal. The first three arguments are unused; the yaw goes
 * in the Local call's (unused) record slot. */
float CollShapeHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *normalOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    return CollShapeHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  (TrackItem *)yaw, normalOut, object, (float *)model); /* yaw fills the unused slot; the model is read as words */
}
