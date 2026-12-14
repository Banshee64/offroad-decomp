/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjKeyPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderStarted;
extern void ObjPathFollowerStep(void);

/* Wait for the path leader to start; then reset the follower (timer, point index,
   ground key), clear object flags 0x11 and start ObjPathFollowerStep in 10 ticks. */
void ObjPathFollowerWaitLead(void)
{
    if (gPathLeaderStarted != 0) {
        SceneObject *object;

        gCurrentTask->timer = 0;
        gCurrentTask->idx = 0;
        gCurrentTask->groundKey = -1;
        object = gCurrentTask->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathFollowerStep, 10);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
