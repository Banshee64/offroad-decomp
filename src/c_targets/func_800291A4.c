/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float gStraightFlipShift;
extern s32 TimeGetLow32(void);
extern float AngleSinCosLerp(s32, float *);
extern void RandSetIndex(s32);
extern float RandSigned(void);
extern float RandAbs(void);
extern s32 RandRange(s32);
extern void ObjMoveStraight(u32 *, u32 *);

void ObjMoveStraightFlipTask(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)context[5];
    float *position = (float *)object;
    float other;
    float x;

    context[6] = (s32)((float)RandRange(0x12C0) + 22400.0f);
    RandSetIndex(TimeGetLow32());
    if (!(RandAbs() < 0.5f)) {
        float z;

        x = position[12] + gStraightFlipShift * AngleSinCosLerp(object[16], &other);
        z = position[14] + gStraightFlipShift * other;

        object[16] -= 0x80000000;
        position[12] = x;
        other = z;
        position[14] = z;
    }
    x = RandSigned() * 0.25f + 1.0f;
    x *= 23.5f;
    context[11] = (s32)x;
    ObjMoveStraight(object, context);
}
