#include "offroad_types.h"

/* Restart a raw task at entry: reset its stack and frame pointers to the end
 * of the item and run it next frame. */
void TaskRestartRaw(OffroadSchedulerItem *item, OffroadSchedulerCallback entry) {
    void *stack_top = item + 1;
    item->context.sp = stack_top;
    item->context.fp = stack_top;
    item->context.ra = entry;
    item->delay = 1;
}
