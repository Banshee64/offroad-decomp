/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_object.h"
/* End the current task. */
void ObjReleaseEnd(void)
{
    TaskSetNext(TASK_CTX(u32)[1],-1);
}
