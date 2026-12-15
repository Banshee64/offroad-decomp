/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 *gFollowerPathA;
extern void ObjPathFollowerWaitLead(void);

/* Start walking the list at gFollowerPathA: word 0 is the count, entries follow. */
void ObjPathFollowerATask(void)
{
    s32 *list = gFollowerPathA;
    s32 count = *list++;

    TASK_CTX(ObjKeyPathCtx)->path = (TrackObjKey *)list;
    TASK_CTX(ObjKeyPathCtx)->count = count;
    TASK_CTX(ObjKeyPathCtx)->section = OBJ_SECTION(TASK_CTX(ObjKeyPathCtx)->obj);
    TASK_CTX(ObjKeyPathCtx)->groundHit = 0;
    TASK_CTX(ObjKeyPathCtx)->obj->slot = 0;
    TASK_CTX(ObjKeyPathCtx)->sound = 0;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}
