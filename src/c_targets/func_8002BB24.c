/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseReset(void);

void ObjRiseStep(void)
{
    s32 remaining = gCurrentTask->timer - gFrameTicks;
    s32 value;

    gCurrentTask->timer = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    gCurrentTask->obj->pos.y += (float)gFrameTicks * gCurrentTask->speed;
    value = gCurrentTask->obj->slot;
    if (value >= 0) {
        gCurrentTask->obj->slot = ObjFindTagged(value, gCurrentTask->section);
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
