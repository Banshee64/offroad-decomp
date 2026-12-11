/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollContactHeightLocal(float, float, s32, s32, s32, TrackItem *, SceneModel *);

/* Sibling of CollShapeHeightRot with one extra pass-through argument: same
 * AngleSinCosLerp lookup and rotation-like combination, forwarded to CollContactHeightLocal. */
void CollContactHeightRot(s32 a0, s32 a1, s32 a2, s32 arg3, s32 arg4, TrackItem *object)
{
    s32 parameter = object->yaw;
    SceneModel *model = object->model;
    float primary = AngleSinCosLerp(parameter, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = primary;
    CollContactHeightLocal(primary * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + primary * dx),
                  parameter, arg3, arg4, object, model);
}
