/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gObjDriftSpeed;
extern float AngleSinCosLerp(s32, float *);
extern void ObjDrift(void *, void *, s32, float, float, float);

/* Drift task: velocity gObjDriftSpeed along the object's heading into task words
   8/10 (word 9, y, zero), then ObjDrift for 1600 ticks. */
void ObjDriftForwardTask(void)
{
    float yawCos;
    float vx;
    float vz;
    float scale;
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)context[5];

    scale = (float)gObjDriftSpeed;
    vx = AngleSinCosLerp(object[16], &yawCos) * scale;
    vz = yawCos * scale;
    context[9] = 0;
    context[8] = (s32)vx;
    context[10] = (s32)vz;
    yawCos = vz;
    ObjDrift(object, context, 0x640, vx, vz, scale);
}
