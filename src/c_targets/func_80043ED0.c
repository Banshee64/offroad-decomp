#include "offroad_types.h"

void TaskRestartRaw(OffroadSchedulerItem *item, OffroadSchedulerCallback entry) {
    void *stack_top = item + 1;
    item->context.sp = stack_top;
    item->context.fp = stack_top;
    item->context.ra = entry;
    item->delay = 1;
}
