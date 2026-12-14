/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float *gScratchMtx;
extern s32 gObjDriftSpeed;
extern void MtxEuler(void *, float *);
extern void ObjDrift(void *, void *, s32, float, float, float);

/* Drift task for the object in task word 5: velocity gObjDriftSpeed along the
   object's facing (third matrix column) into task words 8/9, then ObjDrift for 600
   ticks. Retail stores the y term and then (y term * column z) over word 9, and
   passes an uninitialised float. */
void ObjDriftAlongMtxTask(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)context[5];
    float scale = (float)gObjDriftSpeed;
    float unset; /* passed uninitialised, as in the retail code */
    float component;

    MtxEuler((u8 *)object + 0x3C, gScratchMtx);
    component = scale * gScratchMtx[2];
    context[8] = (s32)component;
    component = scale * gScratchMtx[6];
    context[9] = (s32)component;
    component = component * gScratchMtx[10];
    context[9] = (s32)component;
    ObjDrift(object, context, 600, component, unset, scale);
}
