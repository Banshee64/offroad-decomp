/* kmc-flags: -g */
#include "offroad_object.h"

extern void ObjGroundTiltAngles(u32 *, SceneTask *, float *, float *);
extern s32 MathAngleFromFloat(float *);
extern float FloatRecipSafe(float);

/* Spread the pitch and roll still needed to lie on the ground over settleTicks: set spin X/Z per tick and return settleTicks. */
s32 ObjSettleSpin(u32 *object, SceneTask *motion)
{
    float pitch, roll;
    s32 a, b, ticks;
    float f, scale;

    ObjGroundTiltAngles(object, motion, &pitch, &roll);
    pitch *= 0.000000000931322574615478515625f;
    roll *= 0.000000000931322574615478515625f;
    a = MathAngleFromFloat(&pitch);
    b = MathAngleFromFloat(&roll);
    scale = 0.000000000931322574615478515625f;
    f = a;
    pitch -= f;
    f = pitch * scale;
    roll -= b;
    ticks = motion->settleTicks;
    scale *= roll;
    pitch = f;
    roll = scale;
    f = FloatRecipSafe(ticks);
    pitch *= f;
    roll *= f;
    motion->spin[0] = pitch;
    motion->spin[2] = roll;
    return ticks;
}
