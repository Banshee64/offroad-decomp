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
extern void CollContactHeightLocal(float, float, s32, s32, s32, CollShape *, s32);

/* Sibling of CollShapeHeightRot with one extra pass-through argument: same
 * AngleSinCosLerp lookup and rotation-like combination, forwarded to CollContactHeightLocal. */
void CollContactHeightRot(s32 a0, s32 a1, s32 a2, s32 arg3, s32 arg4, CollShape *object)
{
    s32 parameter = object->yaw;
    s32 word4 = object->unk4;
    float primary = AngleSinCosLerp(parameter, &gCollShapeCos);
    float dz = gCollProbeZ - object->z;
    float dx = gCollProbeX - object->x;
    gCollShapeSin = primary;
    CollContactHeightLocal(primary * dz - dx * gCollShapeCos,
                  0.0f - (dz * gCollShapeCos + primary * dx),
                  parameter, arg3, arg4, object, word4);
}
