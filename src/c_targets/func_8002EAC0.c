/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask,gObjFlagHasTask;
extern void ObjReleaseEnd(void),TaskSetNext(u32,s32);
/* Detach the object from its task, keep 128 and the object's progress in task
   words 6/7 and end through ObjReleaseEnd. */
void ObjReleaseATask(void)
{
    u32 * context=gCurrentTask;
    u32 *object=(u32 *)(unsigned long)context[5];
    u32 * refreshed;
    object[5]&=~gObjFlagHasTask;
    ((u32 *)(unsigned long)context[5])[22]=0;
    refreshed=(u32 *)(unsigned long)context[5];
    context[6]=128;
    context[7]=refreshed[8];
    TaskSetNext((u32)(unsigned long)ObjReleaseEnd,1);
}
