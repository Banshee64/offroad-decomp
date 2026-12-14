/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjSlideCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopWait(void);

/* Put the sliding object back at its start item's x/z, reset the run (distance,
   ground key, slot back to home, current section, no ground slot) and wait in
   ObjSlideLoopWait. */
void ObjSlideLoopReset(void)
{
    gCurrentTask->obj->pos.x = gCurrentTask->points[gCurrentTask->idx].pos.x;
    gCurrentTask->obj->pos.z = gCurrentTask->points[gCurrentTask->idx].pos.z;
    gCurrentTask->groundHit = 0;
    gCurrentTask->groundKey = -1;
    gCurrentTask->curSlot = gCurrentTask->homeSlot;
    gCurrentTask->cell = gCurrentTask->section;
    gCurrentTask->obj->slot = 0;
    gCurrentTask->dist = 0;
    TaskSetNext((u32)ObjSlideLoopWait, 0);
}
