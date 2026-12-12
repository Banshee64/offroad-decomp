/* kmc-flags: -g */
#include "offroad_object.h"

extern void ObjGroundTiltAngles(u32 *, SceneTask *, float *, float *);
extern s32 MathAngleFromFloat(float *);
extern float FloatRecipSafe(float);

/* Convert the two relative projections into the motion's spin X/Z. */
s32 ObjSettleSpin(u32 *object, SceneTask *motion)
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
    value = motion->settleTicks;
    scale *= second;
    first = f;
    second = scale;
    f = FloatRecipSafe(value);
    first *= f;
    second *= f;
    motion->spin[0] = first;
    motion->spin[2] = second;
    return value;
}
