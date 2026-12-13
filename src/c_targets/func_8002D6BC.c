/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjKeyPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gFollowerPathB;
extern void ObjPathFollowerWaitLead(void);

/* Start walking the list at gFollowerPathB: word 0 is the count, entries follow. */
void ObjPathFollowerBTask(void)
{
    s32 *list = gFollowerPathB;
    s32 count = *list++;

    gCurrentTask->path = (TrackObjKey *)list;
    gCurrentTask->count = count;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->groundHit = 0;
    gCurrentTask->obj->slot = 0;
    gCurrentTask->sound = 1;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}
