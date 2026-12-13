/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjKeyPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gLeaderPath;
extern void ObjPathLeaderWaitRacer(void);

/* Start walking the list at gLeaderPath: word 0 is the count, entries follow. */
void ObjPathLeaderTask(void)
{
    s32 *list = gLeaderPath;
    s32 count = *list++;

    gCurrentTask->path = (TrackObjKey *)list;
    gCurrentTask->count = count;
    gCurrentTask->section = OBJ_SECTION(gCurrentTask->obj);
    gCurrentTask->groundHit = 0;
    gCurrentTask->obj->slot = 0;
    gCurrentTask->sound = 0;
    TaskSetNext((u32)ObjPathLeaderWaitRacer, 1);
}
