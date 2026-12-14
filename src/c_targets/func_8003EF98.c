/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollContactHeightLocal(float, float, s32, s32, s32, TrackItem *, SceneModel *);

/* Sibling of CollShapeHeightRot with the extra point-out argument: rotate
 * the probe offset into the object's frame by its yaw (sin/cos kept in
 * gCollShapeSin/Cos) and forward it to CollContactHeightLocal. The first
 * three arguments are unused; the yaw goes in the Local call's unused
 * record slot. */
void CollContactHeightRot(s32 unusedX, s32 unusedZ, s32 unusedShape, s32 key, s32 pointOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    CollContactHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  yaw, key, pointOut, object, model);
}
