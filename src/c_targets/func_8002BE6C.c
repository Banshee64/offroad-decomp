/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gRaceStarted;
extern s32 gFrameTicks;
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjFlyStraightStep(void);

/* Count context word 10 down by gFrameTicks; on expiry restore object word 2
   from context word 9, clear word 7 and continue at ObjFlyStraightStep. */
void ObjDelayedFlyWait(void)
{
    if (gRaceStarted != 0) {
        u32 *context = gCurrentTask;
        s32 remaining = context[10] - gFrameTicks;

        context[10] = remaining;
        if (remaining <= 0) {
            ((u32 *)context[5])[2] = context[9];
            context[7] = 0;
            TaskSetNext((u32)ObjFlyStraightStep, 0);
            return;
        }
    }
    TaskSetNext(gCurrentTask[1], 1);
}
