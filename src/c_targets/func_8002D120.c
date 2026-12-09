/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern s32 *D_80105FA4[];
extern void ObjFree(u32 *);

void ObjFreeWhenAllPassed(void)
{
    if ((s32)gCurrentTask[9] < D_80105FA4[gNumRacers][13] - 1) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
