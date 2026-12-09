/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern u8 *gTrackSections;
extern void ObjRiseReset(void);

void ObjRiseLoopTask(void)
{
    u8 *entry;
    s32 value;
    s32 count;

    gCurrentTask[6] = ((u8 *)gCurrentTask[5])[0x19];
    gCurrentTask[7] = ((signed char *)gCurrentTask[5])[0x18];
    ((u32 *)gCurrentTask[5])[23] = 0x600000A0;
    entry = *(u8 **)(gTrackSections + gCurrentTask[6] * 16 + 12);
    count = ((s32 *)entry)[16] - gCurrentTask[7] - 1;
    gCurrentTask[8] = (u32)(entry + 0x44);
    gCurrentTask[7] = count;
    value = ((u32 *)gCurrentTask[5])[2];
    if (value < 0) {
        /* A KSEG0 pointer (negative as s32) instead of an index. */
        value = ((s16 *)value)[12];
    }
    gCurrentTask[11] = value;
    TaskSetNext((u32)ObjRiseReset, 0);
}
