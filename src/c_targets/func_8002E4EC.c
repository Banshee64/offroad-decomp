/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern s32 *D_80105FA4[];
extern s32 RaceAnyPlayerBetween(s32, s32);
extern void ObjFree(u32 *);
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopStep(void);

void ObjSlideLoopWait(void)
{
    s32 value = ((s32 *)gCurrentTask[5])[8];
    s32 width = gCurrentTask[15];

    if (RaceAnyPlayerBetween(value - width, value + (width >> 3)) != 0) {
        TaskSetNext((u32)ObjSlideLoopStep, 0);
        return;
    }
    if ((s32)gCurrentTask[10] < D_80105FA4[gNumRacers][13] - 1) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~gObjFlagHasTask;
        ((u32 *)gCurrentTask[5])[22] = 0;
        ObjFree((u32 *)gCurrentTask[5]);
        TaskSetNext(gCurrentTask[1], -1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
