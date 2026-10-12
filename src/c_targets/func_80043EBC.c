#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;

void func_80043EBC(void *callback, int delay) {
    currentSchedulerItem->delay = delay;
    currentSchedulerItem->callback = callback;
}
