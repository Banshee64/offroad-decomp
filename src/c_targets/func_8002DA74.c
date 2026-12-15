/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 *gLeaderPath;
extern void ObjPathLeaderWaitRacer(void);

/* Start walking the list at gLeaderPath: word 0 is the count, entries follow. */
void ObjPathLeaderTask(void)
{
    s32 *list = gLeaderPath;
    s32 count = *list++;

    TASK_CTX(ObjKeyPathCtx)->path = (TrackObjKey *)list;
    TASK_CTX(ObjKeyPathCtx)->count = count;
    TASK_CTX(ObjKeyPathCtx)->section = OBJ_SECTION(TASK_CTX(ObjKeyPathCtx)->obj);
    TASK_CTX(ObjKeyPathCtx)->groundHit = 0;
    TASK_CTX(ObjKeyPathCtx)->obj->slot = 0;
    TASK_CTX(ObjKeyPathCtx)->sound = 0;
    TaskSetNext((u32)ObjPathLeaderWaitRacer, 1);
}
