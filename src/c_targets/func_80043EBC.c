#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;

/* Set the current task's next callback and its delay in frames (-1 ends the
 * task). */
void TaskSetNext(void *callback, int delay) {
    currentSchedulerItem->delay = delay;
    currentSchedulerItem->callback = callback;
}
