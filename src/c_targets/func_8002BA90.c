/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseStep(void);

void ObjRiseDelay(void)
{
    s32 remaining = gCurrentTask[10] - gFrameTicks;

    gCurrentTask[10] = remaining;
    if (remaining <= 0) {
        s32 value;

        ((u32 *)gCurrentTask[5])[2] = gCurrentTask[11];
        gCurrentTask[10] = 150;
        value = ((u32 *)gCurrentTask[5])[2];
        if (value >= 0) {
            ((u32 *)gCurrentTask[5])[2] = ObjFindTagged(value, gCurrentTask[6]);
        }
        TaskSetNext((u32)ObjRiseStep, 1);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
