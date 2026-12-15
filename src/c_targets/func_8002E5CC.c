/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_collision.h"
extern s32 gObjGroundNormalPtr;
extern void ObjSlideLoopReset(void);

/* Slide the object along its velocity until the run distance (dist) reaches the
   limit (runDist), then ObjSlideLoopReset; on ground keep a pointer slot found in
   the section, else fall back to the previous slot. */
void ObjSlideLoopStep(void)
{
    ObjSlideCtx *context = TASK_CTX(ObjSlideCtx);
    float ticks;

    if (context->dist >= context->runDist) {
        TaskSetNext((u32)ObjSlideLoopReset, 0);
        return;
    }
    /* One source line: with -g a line break here would add a nop. */
    ticks = (float)gFrameTicks; context->obj->pos.x += context->velX * ticks;
    context->obj->pos.z += context->velZ * ticks;
    context->dist += context->speed * ticks;
    if (CollGroundHeightSkip(context->obj->pos.x, context->obj->pos.z, &context->cell, (void *)gObjGroundNormalPtr,
                      (TrackItem **)&context->groundHit, &context->groundKey) != 1.17549421e-38f) { /* the normal pointer and groundHit are words here */
        s32 slot = ObjFindTaggedInList((TrackItem *)TASK_CTX(ObjSlideCtx)->groundHit, gCollHitCellIndex, TASK_CTX(ObjSlideCtx)->cell, TASK_CTX(ObjSlideCtx)->obj->slot); /* groundHit is a word field in this context */

        if (slot < 0) {
            TASK_CTX(ObjSlideCtx)->obj->slot = slot;
        } else {
            TASK_CTX(ObjSlideCtx)->obj->slot = TASK_CTX(ObjSlideCtx)->curSlot;
        }
        TASK_CTX(ObjSlideCtx)->curSlot = TASK_CTX(ObjSlideCtx)->obj->slot;
    }
    TaskSetNext(TASK_CTX(ObjSlideCtx)->callback, 1);
}
