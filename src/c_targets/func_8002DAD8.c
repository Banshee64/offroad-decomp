/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderStarted;
extern s32 RaceAnyPlayerAtSector(s32);
extern void ObjPathLeaderStep(void);

void ObjPathLeaderWaitRacer(void)
{
    if (RaceAnyPlayerAtSector(gCurrentTask[10] + 1) != 0) {
        u32 *object;

        gCurrentTask[6] = 0;
        gCurrentTask[9] = 0;
        gCurrentTask[12] = -1;
        gPathLeaderStarted = 1;
        object = (u32 *)gCurrentTask[5];
        object[5] &= ~0x11;
        TaskSetNext((u32)ObjPathLeaderStep, 10);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
