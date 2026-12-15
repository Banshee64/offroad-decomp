#include "offroad_types.h"


/* Set the current task's next callback and its delay in frames (-1 ends the
 * task). */
void TaskSetNext(u32 callback, s32 delay) {
    currentSchedulerItem->delay = delay;
    currentSchedulerItem->callback = (OffroadSchedulerCallback)(unsigned long)callback;
}
