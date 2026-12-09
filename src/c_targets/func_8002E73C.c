/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 RaceAnyPlayerPast(s32);
extern void ObjMoveForwardStep(void);

void ObjMoveForwardTask(void)
{
    if (RaceAnyPlayerPast(((s32 *)gCurrentTask[5])[8] - 0x25800) != 0) {
        u32 value = ((u8 *)gCurrentTask[5])[0x19];

        gCurrentTask[8] = 0;
        gCurrentTask[9] = 0;
        gCurrentTask[10] = -1;
        gCurrentTask[9] = 0;
        gCurrentTask[7] = value;
        TaskSetNext((u32)ObjMoveForwardStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
