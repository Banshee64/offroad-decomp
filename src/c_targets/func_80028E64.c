/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern u32 *gCurrentTask;
extern void ObjAwaitApproach(u32 *, u32 *);
/* Approach-sound task for the object in task word 5: ObjAwaitApproach with range
   12800, sound 255 at volume 255. */
void ObjApproachSound255Task(void)
{
    u32 *context = gCurrentTask;
    u32 *object = (u32 *)(unsigned long)context[5];
    context[6] = 12800;
    context[7] = 255;
    context[8] = 255;
    ObjAwaitApproach(context, object);
}
