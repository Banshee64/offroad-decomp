/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x24];
    float spinX;
    u8 pad28[0x4];
    float spinZ;
    u8 pad30[0x1C];
    s32 unk4C;
} Motion;

extern void ObjGroundTiltAngles(u32 *, Motion *, float *, float *);
extern s32 MathAngleFromFloat(float *);
extern float FloatRecipSafe(float);

/* Convert the two relative projections into the motion's spin X/Z. */
s32 ObjSettleSpin(u32 *object, Motion *motion)
{
    float first, second;
    s32 a, b, value;
    float f, scale;

    ObjGroundTiltAngles(object, motion, &first, &second);
    first *= 0.000000000931322574615478515625f;
    second *= 0.000000000931322574615478515625f;
    a = MathAngleFromFloat(&first);
    b = MathAngleFromFloat(&second);
    scale = 0.000000000931322574615478515625f;
    f = a;
    first -= f;
    f = first * scale;
    second -= b;
    value = motion->unk4C;
    scale *= second;
    first = f;
    second = scale;
    f = FloatRecipSafe(value);
    first *= f;
    second *= f;
    motion->spinX = first;
    motion->spinZ = second;
    return value;
}
