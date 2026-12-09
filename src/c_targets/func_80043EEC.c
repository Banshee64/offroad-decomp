#include "offroad_types.h"

void TaskRestart(OffroadSchedulerItem *item, OffroadSchedulerCallback callback) {
    item->callback = callback;
    item->delay = 1;
}
