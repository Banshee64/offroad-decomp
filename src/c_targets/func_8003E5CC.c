/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    s32 flags;
    s32 unk4;
    u8 pad8[0xC];
    float x;
    u8 pad18[0x4];
    float z;
    s32 yaw;
} CollShape;

extern float gCollProbeZ, gCollShapeCos, gCollShapeSin, gCollProbeX;
extern float AngleSinCosLerp(s32, float *);
extern void CollShapeHeightLocal(float, float, s32, s32, CollShape *, s32);

/* Look up object->yaw with AngleSinCosLerp (returns one value, stores a companion in
 * gCollShapeCos), combine both with the offsets (gCollProbeX - object->x,
 * gCollProbeZ - object->z) in a rotation-like 2x2 form, and pass the pair on. */
void CollShapeHeightRot(s32 a0, s32 a1, s32 a2, s32 arg3, CollShape *object)
{
    s32 parameter = object->yaw;
    s32 word4 = object->unk4;
    float primary = AngleSinCosLerp(parameter, &gCollShapeCos);
    float dz = gCollProbeZ - object->z;
    float dx = gCollProbeX - object->x;
    gCollShapeSin = primary;
    CollShapeHeightLocal(primary * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + primary * dx),
                  parameter, arg3, object, word4);
}
