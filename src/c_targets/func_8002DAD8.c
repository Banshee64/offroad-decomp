/* kmc-flags: -g */
#include "offroad_object.h"
extern s32 gPathLeaderStarted;
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjPathLeaderStep(void);

/* Wait until a player reaches the sector after the leader's; then reset it (timer,
   point index, ground key), raise gPathLeaderStarted, clear object flags 0x11 and
   start ObjPathLeaderStep in 10 ticks. */
void ObjPathLeaderWaitRacer(void)
{
    if (RaceAnyPlayerAtSector(TASK_CTX(ObjKeyPathCtx)->section + 1) != 0) {
        SceneObject *object;

        TASK_CTX(ObjKeyPathCtx)->timer = 0;
        TASK_CTX(ObjKeyPathCtx)->idx = 0;
        TASK_CTX(ObjKeyPathCtx)->groundKey = -1;
        gPathLeaderStarted = 1;
        object = TASK_CTX(ObjKeyPathCtx)->obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathLeaderStep, 10);
        return;
    }
    TaskSetNext(TASK_CTX(ObjKeyPathCtx)->callback, 1);
}
