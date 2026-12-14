/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjDriftCtx *gCurrentTask; /* current scheduler context */
extern s32 gObjDriftSpeed;
extern float AngleSinCosLerp(s32, float *);
extern void ObjDrift(SceneObject *, ObjDriftCtx *, s32, float, float, float);

/* Drift task: velocity gObjDriftSpeed along the object's heading into the task's
   vx/vz (vy zero), then ObjDrift for 1600 ticks. */
void ObjDriftForwardTask(void)
{
    float yawCos;
    float vx;
    float vz;
    float scale;
    ObjDriftCtx *context = gCurrentTask;
    SceneObject *object = context->obj;

    scale = (float)gObjDriftSpeed;
    vx = AngleSinCosLerp(object->angle[1], &yawCos) * scale;
    vz = yawCos * scale;
    context->vy = 0;
    context->vx = (s32)vx;
    context->vz = (s32)vz;
    yawCos = vz;
    ObjDrift(object, context, 0x640, vx, vz, scale);
}
