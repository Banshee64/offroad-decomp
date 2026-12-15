/* kmc-flags: -g */
#include "offroad_collision.h"
#include "offroad_draw.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;

/* Sibling of CollShapeHeightRot with the extra point-out argument: rotate
 * the probe offset into the object's frame by its yaw (sin/cos kept in
 * gCollShapeSin/Cos) and forward it to CollContactHeightLocal. The first
 * three arguments are unused; the yaw goes in the Local call's unused
 * record slot. */
float CollContactHeightRot(float unusedX, float unusedZ, TrackItem *unusedShape, float *key, float *pointOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    return CollContactHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  (TrackItem *)yaw, key, pointOut, object, (float *)model); /* yaw fills the unused slot; the model is read as words */
}
