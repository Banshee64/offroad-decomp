/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gObjDriftSpeed;
extern float AngleSinCosLerp(s32, float *);
extern void ObjDrift(void *, void *, s32, float, float, float);

void ObjDriftForwardTask(void)
{
    float other;
    float x;
    float y;
    float scale;
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)context[5];

    scale = (float)gObjDriftSpeed;
    x = AngleSinCosLerp(object[16], &other) * scale;
    y = other * scale;
    context[9] = 0;
    context[8] = (s32)x;
    context[10] = (s32)y;
    other = y;
    ObjDrift(object, context, 0x640, x, y, scale);
}
