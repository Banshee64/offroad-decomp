/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_race.h"
extern void ObjToppleStep(void);

/* Count down the topple delay (task word 8); when it runs out start ObjToppleStep
   with the timer at 1. */
void ObjToppleDelay(void)
{
    s32 remaining = TASK_CTX(u32)[8] - gFrameTicks;

    TASK_CTX(u32)[8] = remaining;
    if (remaining <= 0) {
        TASK_CTX(u32)[8] = 1;
        TaskSetNext((u32)ObjToppleStep, 1);
        return;
    }
    TaskSetNext(TASK_CTX(u32)[1], 1);
}
