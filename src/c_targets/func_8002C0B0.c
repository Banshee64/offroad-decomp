/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjCellFlyWait(void);

/* Snapshot fields of the object in context word 5, clear its word 2 and flags 0x11. */
void ObjCellFlyTask(void)
{
    u32 *object;

    gCurrentTask[6] = 0;
    gCurrentTask[8] = ((u8 *)gCurrentTask[5])[0x19];
    gCurrentTask[9] = ((u32 *)gCurrentTask[5])[2];
    ((u32 *)gCurrentTask[5])[2] = 0;
    object = (u32 *)gCurrentTask[5];
    object[5] &= ~0x11;
    TaskSetNext((u32)ObjCellFlyWait, 0);
}
