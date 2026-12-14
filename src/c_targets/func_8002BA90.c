/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjRiseCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseStep(void);

/* Count down the delay (task timer); when it runs out restore the home slot
   (homeSlot), set a 150-tick rise, look the slot up in the section and start ObjRiseStep. */
void ObjRiseDelay(void)
{
    s32 remaining = gCurrentTask->timer - gFrameTicks;

    gCurrentTask->timer = remaining;
    if (remaining <= 0) {
        s32 slot;

        gCurrentTask->obj->slot = gCurrentTask->homeSlot;
        gCurrentTask->timer = 150;
        slot = gCurrentTask->obj->slot;
        if (slot >= 0) {
            gCurrentTask->obj->slot = ObjFindTagged(slot, gCurrentTask->section);
        }
        TaskSetNext((u32)ObjRiseStep, 1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
