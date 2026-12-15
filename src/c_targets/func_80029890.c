/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"
extern s32 gObjDriftSpeed;
extern void ObjDrift(SceneObject *, ObjDriftCtx *, s32, float, float, float);

/* Drift task for the task's object: velocity gObjDriftSpeed along the
   object's facing (third matrix column) into the task's vx/vy, then ObjDrift for 600
   ticks. Retail stores the y term and then (y term * column z) over vy, and
   passes an uninitialised float. */
void ObjDriftAlongMtxTask(void)
{
    ObjDriftCtx *context = TASK_CTX(ObjDriftCtx);
    SceneObject *object = context->obj;
    float scale = (float)gObjDriftSpeed;
    float unset; /* passed uninitialised, as in the retail code */
    float component;

    MtxEuler(object->angle, gScratchMtx->m);
    component = scale * gScratchMtx->m[0][2];
    context->vx = (s32)component;
    component = scale * gScratchMtx->m[1][2];
    context->vy = (s32)component;
    component = component * gScratchMtx->m[2][2];
    context->vy = (s32)component;
    ObjDrift(object, context, 600, component, unset, scale);
}
