/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void ObjSlideLoopWait(void);

/* Put the sliding object back at its start item's x/z, reset the run (distance,
   ground key, slot back to home, current section, no ground slot) and wait in
   ObjSlideLoopWait. */
void ObjSlideLoopReset(void)
{
    ((float *)gCurrentTask[5])[12] = ((float *)(gCurrentTask[8] + gCurrentTask[7] * 0x24))[5];
    ((float *)gCurrentTask[5])[14] = ((float *)(gCurrentTask[8] + gCurrentTask[7] * 0x24))[7];
    gCurrentTask[12] = 0;
    gCurrentTask[14] = -1;
    gCurrentTask[13] = gCurrentTask[11];
    gCurrentTask[10] = gCurrentTask[6];
    ((u32 *)gCurrentTask[5])[2] = 0;
    gCurrentTask[9] = 0;
    TaskSetNext((u32)ObjSlideLoopWait, 0);
}
