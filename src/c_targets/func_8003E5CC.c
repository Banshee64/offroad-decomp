/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollShapeHeightLocal(float, float, s32, s32, TrackItem *, SceneModel *);

/* Rotate the probe offset (gCollProbeX/Z - object->pos) into the object's
 * frame by its yaw (sin/cos kept in gCollShapeSin/Cos) and pass it to
 * CollShapeHeightLocal. The first three arguments are unused; the yaw goes
 * in the Local call's (unused) record slot. */
void CollShapeHeightRot(s32 unusedX, s32 unusedZ, s32 unusedShape, s32 normalOut, TrackItem *object)
{
    s32 yaw = object->yaw;
    SceneModel *model = object->model;
    float sinYaw = AngleSinCosLerp(yaw, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = sinYaw;
    CollShapeHeightLocal(sinYaw * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + sinYaw * dx),
                  yaw, normalOut, object, model);
}
