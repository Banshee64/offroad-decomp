/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"

extern void ObjRiseReset(void);

/* Raise the object by speed per tick until the timer runs out (then ObjRiseReset),
   keeping its ground slot looked up in its section. */
void ObjRiseStep(void)
{
    s32 remaining = TASK_CTX(ObjRiseCtx)->timer - gFrameTicks;
    s32 slot;

    TASK_CTX(ObjRiseCtx)->timer = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    TASK_CTX(ObjRiseCtx)->obj->pos.y += (float)gFrameTicks * TASK_CTX(ObjRiseCtx)->speed;
    slot = TASK_CTX(ObjRiseCtx)->obj->slot;
    if (slot >= 0) {
        TASK_CTX(ObjRiseCtx)->obj->slot = ObjFindTagged(slot, TASK_CTX(ObjRiseCtx)->section);
    }
    TaskSetNext(TASK_CTX(ObjRiseCtx)->callback, 1);
}
