/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gFollowerPathA;
extern void ObjPathFollowerWaitLead(void);

/* Start walking the list at gFollowerPathA: word 0 is the count, entries follow. */
void ObjPathFollowerATask(void)
{
    s32 *list = gFollowerPathA;
    s32 count = *list++;

    gCurrentTask[7] = (u32)list;
    gCurrentTask[8] = count;
    gCurrentTask[10] = ((u8 *)gCurrentTask[5])[0x19];
    gCurrentTask[11] = 0;
    ((u32 *)gCurrentTask[5])[2] = 0;
    gCurrentTask[13] = 0;
    TaskSetNext((u32)ObjPathFollowerWaitLead, 1);
}
