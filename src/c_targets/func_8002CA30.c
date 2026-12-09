/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gPathLeaderDone;
extern void ObjToppleDelay(void);

void ObjToppleTask(void)
{
    if (gPathLeaderDone != 0) {
        u32 *object = (u32 *)gCurrentTask[5];

        object[5] &= ~0x11;
        gCurrentTask[9] = ((u8 *)gCurrentTask[5])[0x19];
        gCurrentTask[6] = 0;
        ((float *)gCurrentTask)[7] = (s32)((u32 *)gCurrentTask[5])[15];
        gCurrentTask[10] = 0;
        gCurrentTask[8] = 58;
        TaskSetNext((u32)ObjToppleDelay, 1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
