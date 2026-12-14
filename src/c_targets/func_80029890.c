/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjDriftCtx *gCurrentTask; /* current scheduler context */
extern float *gScratchMtx;
extern s32 gObjDriftSpeed;
extern void MtxEuler(void *, float *);
extern void ObjDrift(SceneObject *, ObjDriftCtx *, s32, float, float, float);

/* Drift task for the task's object: velocity gObjDriftSpeed along the
   object's facing (third matrix column) into the task's vx/vy, then ObjDrift for 600
   ticks. Retail stores the y term and then (y term * column z) over vy, and
   passes an uninitialised float. */
void ObjDriftAlongMtxTask(void)
{
    ObjDriftCtx *context = gCurrentTask;
    SceneObject *object = context->obj;
    float scale = (float)gObjDriftSpeed;
    float unset; /* passed uninitialised, as in the retail code */
    float component;

    MtxEuler(object->angle, gScratchMtx);
    component = scale * gScratchMtx[2];
    context->vx = (s32)component;
    component = scale * gScratchMtx[6];
    context->vy = (s32)component;
    component = component * gScratchMtx[10];
    context->vy = (s32)component;
    ObjDrift(object, context, 600, component, unset, scale);
}
