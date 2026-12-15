/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
extern void ObjFlyStraightStep(void);

/* Count the task timer down by gFrameTicks; on expiry restore the object's slot
   from homeSlot, clear the sound handle and continue at ObjFlyStraightStep. */
void ObjDelayedFlyWait(void)
{
    if (gRaceStarted != 0) {
        ObjDelayedFlyCtx *context = TASK_CTX(ObjDelayedFlyCtx);
        s32 remaining = context->timer - gFrameTicks;

        context->timer = remaining;
        if (remaining <= 0) {
            context->obj->slot = context->homeSlot;
            context->sound = 0;
            TaskSetNext((u32)ObjFlyStraightStep, 0);
            return;
        }
    }
    TaskSetNext(TASK_CTX(ObjDelayedFlyCtx)->callback, 1);
}
