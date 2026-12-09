/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern float *gScratchMtx;
extern s32 gObjDriftSpeed;
extern void MtxEuler(void *, float *);
extern void ObjDrift(void *, void *, s32, float, float, float);

void ObjDriftAlongMtxTask(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)context[5];
    float scale = (float)gObjDriftSpeed;
    float unset; /* passed uninitialised, as in the retail code */
    float v;

    MtxEuler((u8 *)object + 0x3C, gScratchMtx);
    v = scale * gScratchMtx[2];
    context[8] = (s32)v;
    v = scale * gScratchMtx[6];
    context[9] = (s32)v;
    v = v * gScratchMtx[10];
    context[9] = (s32)v;
    ObjDrift(object, context, 600, v, unset, scale);
}
