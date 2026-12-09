/* kmc-flags: -g */
#include "offroad_types.h"

extern void ObjGroundTiltAngles(u32 *, float *, float *, float *);
extern s32 MathAngleFromFloat(float *);
extern float FloatRecipSafe(float);

/* Convert the two relative projections into the object's output components. */
s32 ObjSettleSpin(u32 *object, float *vector)
{
    float first, second;
    s32 a, b, value;
    float f, scale;

    ObjGroundTiltAngles(object, vector, &first, &second);
    first *= 0.000000000931322574615478515625f;
    second *= 0.000000000931322574615478515625f;
    a = MathAngleFromFloat(&first);
    b = MathAngleFromFloat(&second);
    scale = 0.000000000931322574615478515625f;
    f = a;
    first -= f;
    f = first * scale;
    second -= b;
    value = ((s32 *)vector)[0x4C / 4];
    scale *= second;
    first = f;
    second = scale;
    f = FloatRecipSafe(value);
    first *= f;
    second *= f;
    vector[0x24 / 4] = first;
    vector[0x2C / 4] = second;
    return value;
}
