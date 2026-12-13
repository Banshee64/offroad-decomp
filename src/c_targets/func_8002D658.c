/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjKeyPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gFollowerPathA;
extern void ObjPathFollowerWaitLead(void);

/* Start walking the list at gFollowerPathA: word 0 is the count, entries follow. */
void ObjPathFollowerATask(void)
{
    s32 *list = gFollowerPathA;
    s32 count = *list++;

    gCurrentTask->path = (TrackObjKey *)list;
    gCurrentTask->count = count;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->groundHit = 0;
    gCurrentTask->obj->slot = 0;
    gCurrentTask->sound = 0;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}
