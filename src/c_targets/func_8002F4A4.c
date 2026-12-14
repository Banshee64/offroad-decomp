/* kmc-flags: -g */
/* Detach the task's object from it (gObjFlagHasTask, task link), free the object and end the task. */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask,gObjFlagHasTask;
extern void ObjFree(u32 *),TaskSetNext(u32,s32);
void ObjRemoveTask(void)
{
    u32 * context=gCurrentTask;
    u32 * object=(u32 *)(unsigned long)context[5];
    object[5]&=~gObjFlagHasTask;
    ((u32 *)(unsigned long)context[5])[22]=0;
    ObjFree((u32 *)(unsigned long)context[5]);
    TaskSetNext(gCurrentTask[1],-1);
}
