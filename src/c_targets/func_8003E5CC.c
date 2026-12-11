/* kmc-flags: -g */
#include "offroad_collision.h"

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollShapeHeightLocal(float, float, s32, s32, TrackItem *, SceneModel *);

/* Look up object->yaw with AngleSinCosLerp (returns one value, stores a companion in
 * gCollShapeCos), combine both with the offsets (gCollProbeX - object->pos.x,
 * gCollProbeZ - object->pos.z) in a rotation-like 2x2 form, and pass the pair on. */
void CollShapeHeightRot(s32 a0, s32 a1, s32 a2, s32 arg3, TrackItem *object)
{
    s32 parameter = object->yaw;
    SceneModel *model = object->model;
    float primary = AngleSinCosLerp(parameter, &gCollShapeCos);
    float dz = gCollProbeZ - object->pos.z;
    float dx = gCollProbeX - object->pos.x;
    gCollShapeSin = primary;
    CollShapeHeightLocal(primary * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + primary * dx),
                  parameter, arg3, object, model);
}
