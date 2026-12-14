/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void TaskSetNext(u32,s32);
/* Task step that ends the current task. */
void TaskEndStep(void)
{
    TaskSetNext(gCurrentTask[1],-1);
}
