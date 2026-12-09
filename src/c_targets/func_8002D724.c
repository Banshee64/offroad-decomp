/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderStarted;
extern void ObjPathFollowerStep(void);

void ObjPathFollowerWaitLead(void)
{
    if (gPathLeaderStarted != 0) {
        u32 *object;

        gCurrentTask[6] = 0;
        gCurrentTask[9] = 0;
        gCurrentTask[12] = -1;
        object = (u32 *)gCurrentTask[5];
        object[5] &= ~0x11;
        TaskSetNext((u32)ObjPathFollowerStep, 10);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
