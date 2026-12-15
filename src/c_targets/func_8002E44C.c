/* kmc-flags: -g */
#include "offroad_object.h"
extern void ObjSlideLoopWait(void);

/* Put the sliding object back at its start item's x/z, reset the run (distance,
   ground key, slot back to home, current section, no ground slot) and wait in
   ObjSlideLoopWait. */
void ObjSlideLoopReset(void)
{
    TASK_CTX(ObjSlideCtx)->obj->pos.x = TASK_CTX(ObjSlideCtx)->points[TASK_CTX(ObjSlideCtx)->idx].pos.x;
    TASK_CTX(ObjSlideCtx)->obj->pos.z = TASK_CTX(ObjSlideCtx)->points[TASK_CTX(ObjSlideCtx)->idx].pos.z;
    TASK_CTX(ObjSlideCtx)->groundHit = 0;
    TASK_CTX(ObjSlideCtx)->groundKey = -1;
    TASK_CTX(ObjSlideCtx)->curSlot = TASK_CTX(ObjSlideCtx)->homeSlot;
    TASK_CTX(ObjSlideCtx)->cell = TASK_CTX(ObjSlideCtx)->section;
    TASK_CTX(ObjSlideCtx)->obj->slot = 0;
    TASK_CTX(ObjSlideCtx)->dist = 0;
    TaskSetNext((u32)ObjSlideLoopWait, 0);
}
