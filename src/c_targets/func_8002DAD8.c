/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjKeyPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderStarted;
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjPathLeaderStep(void);

/* Wait until a player reaches the sector after the leader's; then reset it (timer,
   point index, ground key), raise gPathLeaderStarted, clear object flags 0x11 and
   start ObjPathLeaderStep in 10 ticks. */
void ObjPathLeaderWaitRacer(void)
{
    if (RaceAnyPlayerAtSector(gCurrentTask->section + 1) != 0) {
        SceneObject *object;

        gCurrentTask->timer = 0;
        gCurrentTask->idx = 0;
        gCurrentTask->groundKey = -1;
        gPathLeaderStarted = 1;
        object = gCurrentTask->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathLeaderStep, 10);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
