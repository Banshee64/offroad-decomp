/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern void ObjToppleStep(void);

void ObjToppleDelay(void)
{
    s32 remaining = gCurrentTask[8] - gFrameTicks;

    gCurrentTask[8] = remaining;
    if (remaining <= 0) {
        gCurrentTask[8] = 1;
        TaskSetNext((u32)ObjToppleStep, 1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
