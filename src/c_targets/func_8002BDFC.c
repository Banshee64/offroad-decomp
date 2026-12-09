/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjDelayedFlyWait(void);

/* Same as ObjCellFlyTask plus context word 10 = 40. */
void ObjDelayedFlyTask(void)
{
    u32 *object;

    gCurrentTask[6] = 0;
    gCurrentTask[8] = ((u8 *)gCurrentTask[5])[0x19];
    gCurrentTask[9] = ((u32 *)gCurrentTask[5])[2];
    ((u32 *)gCurrentTask[5])[2] = 0;
    object = (u32 *)gCurrentTask[5];
    gCurrentTask[10] = 40;
    object[5] &= ~0x11;
    TaskSetNext((u32)ObjDelayedFlyWait, 0);
}
