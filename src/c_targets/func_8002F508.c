/* kmc-flags: -g */
/* Detach the current object without running the additional cleanup callback. */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask,gObjFlagHasTask;
extern void TaskSetNext(u32,s32);
void ObjDetachExit(void)
{
    u32 * context=gCurrentTask;
    u32 * object=(u32 *)(unsigned long)context[5];
    object[5]&=~gObjFlagHasTask;
    ((u32 *)(unsigned long)context[5])[22]=0;
    TaskSetNext(context[1],-1);
}
