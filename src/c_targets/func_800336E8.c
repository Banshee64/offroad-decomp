/* kmc-flags: -g */
#include "offroad_dma_matching.h"
#include "offroad_object.h"
/* Task step that ends the current task. */
void TaskEndStep(void)
{
    TaskSetNext(TASK_CTX(u32)[1],-1);
}
