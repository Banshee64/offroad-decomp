/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gPathLeaderStarted;
extern void ObjPathFollowerStep(void);

/* Wait for the path leader to start; then reset the follower (timer, point index,
   ground key), clear object flags 0x11 and start ObjPathFollowerStep in 10 ticks. */
void ObjPathFollowerWaitLead(void)
{
    if (gPathLeaderStarted != 0) {
        SceneObject *object;

        TASK_CTX(ObjKeyPathCtx)->timer = 0;
        TASK_CTX(ObjKeyPathCtx)->idx = 0;
        TASK_CTX(ObjKeyPathCtx)->groundKey = -1;
        object = TASK_CTX(ObjKeyPathCtx)->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathFollowerStep, 10);
        return;
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}
