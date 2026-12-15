/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
extern void ObjRiseStep(void);

/* Count down the delay (task timer); when it runs out restore the home slot
   (homeSlot), set a 150-tick rise, look the slot up in the section and start ObjRiseStep. */
void ObjRiseDelay(void)
{
    s32 remaining = TASK_CTX(ObjRiseCtx)->timer - gFrameTicks;

    TASK_CTX(ObjRiseCtx)->timer = remaining;
    if (remaining <= 0) {
        s32 slot;

        TASK_CTX(ObjRiseCtx)->obj->slot = TASK_CTX(ObjRiseCtx)->homeSlot;
        TASK_CTX(ObjRiseCtx)->timer = 150;
        slot = TASK_CTX(ObjRiseCtx)->obj->slot;
        if (slot >= 0) {
            TASK_CTX(ObjRiseCtx)->obj->slot = ObjFindTagged(slot, TASK_CTX(ObjRiseCtx)->section);
        }
        TaskSetNext((u32)ObjRiseStep, 1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjRiseCtx)->callback, 1);
}
