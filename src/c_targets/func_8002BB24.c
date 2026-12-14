/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseReset(void);

/* Raise the object by speed per tick until the timer runs out (then ObjRiseReset),
   keeping its ground slot looked up in its section. */
void ObjRiseStep(void)
{
    s32 remaining = gCurrentTask->timer - gFrameTicks;
    s32 slot;

    gCurrentTask->timer = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    gCurrentTask->obj->pos.y += (float)gFrameTicks * gCurrentTask->speed;
    slot = gCurrentTask->obj->slot;
    if (slot >= 0) {
        gCurrentTask->obj->slot = ObjFindTagged(slot, gCurrentTask->section);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
