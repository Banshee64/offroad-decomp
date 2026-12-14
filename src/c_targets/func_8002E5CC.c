/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjSlideCtx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern s32 gObjGroundNormalPtr;
extern s32 gCollHitCellIndex;
extern float CollGroundHeightSkip(float, float, s32 *, s32, s32 *, s32 *);
extern s32 ObjFindTaggedInList(s32, s32, s32, s32);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopReset(void);

/* Slide the object along its velocity until the run distance (dist) reaches the
   limit (runDist), then ObjSlideLoopReset; on ground keep a pointer slot found in
   the section, else fall back to the previous slot. */
void ObjSlideLoopStep(void)
{
    ObjSlideCtx *context = gCurrentTask;
    float ticks;

    if (context->dist >= context->runDist) {
        TaskSetNext((u32)ObjSlideLoopReset, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    ticks = (float)gFrameTicks; context->obj->pos.x += context->velX * ticks;
    context->obj->pos.z += context->velZ * ticks;
    context->dist += context->speed * ticks;
    if (CollGroundHeightSkip(context->obj->pos.x, context->obj->pos.z, &context->cell, gObjGroundNormalPtr,
                      &context->groundHit, &context->groundKey) != 1.17549421e-38f) {
        s32 slot = ObjFindTaggedInList(gCurrentTask->groundHit, gCollHitCellIndex, gCurrentTask->cell, gCurrentTask->obj->slot);

        if (slot < 0) {
            gCurrentTask->obj->slot = slot;
        } else {
            gCurrentTask->obj->slot = gCurrentTask->curSlot;
        }
        gCurrentTask->curSlot = gCurrentTask->obj->slot;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
