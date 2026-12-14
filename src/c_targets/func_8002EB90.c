/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void TaskSetNext(u32,s32);
/* End the current task. */
void ObjReleaseEnd(void)
{
    TaskSetNext(gCurrentTask[1],-1);
}
