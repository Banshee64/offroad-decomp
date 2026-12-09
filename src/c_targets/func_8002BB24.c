/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 gFrameTicks;
extern s32 ObjFindTagged(s32, s32);
extern void ObjRiseReset(void);

void ObjRiseStep(void)
{
    s32 remaining = gCurrentTask[10] - gFrameTicks;
    s32 value;

    gCurrentTask[10] = remaining;
    if (remaining <= 0) {
        TaskSetNext((u32)ObjRiseReset, 0);
        return;
    }
    ((float *)gCurrentTask[5])[13] += (float)gFrameTicks * ((float *)gCurrentTask)[9];
    value = ((s32 *)gCurrentTask[5])[2];
    if (value >= 0) {
        ((s32 *)gCurrentTask[5])[2] = ObjFindTagged(value, gCurrentTask[6]);
    }
    TaskSetNext(gCurrentTask[1], 1);
}
