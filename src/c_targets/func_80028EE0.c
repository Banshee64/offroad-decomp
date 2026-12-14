/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void ObjAwaitApproach(u32 *, u32 *);
/* Approach task for the object in task word 5: ObjAwaitApproach with range 6400
   and no sound. */
void ObjApproachSilentTask(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)(unsigned long)context[5];
    context[6] = 6400;
    context[7] = 0;
    ObjAwaitApproach(context, object);
}
