#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;

void TaskSetNext(void *callback, int delay) {
    currentSchedulerItem->delay = delay;
    currentSchedulerItem->callback = callback;
}
