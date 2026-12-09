/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void ObjAwaitApproach(u32 *, u32 *);
void ObjApproachSilentTask(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)(unsigned long)context[5];
    context[6] = 6400;
    context[7] = 0;
    ObjAwaitApproach(context, object);
}
