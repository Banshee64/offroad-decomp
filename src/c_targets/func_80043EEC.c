#include "offroad_types.h"

/* Point a task's callback at callback and run it next frame. */
void TaskRestart(OffroadSchedulerItem *item, OffroadSchedulerCallback callback) {
    item->callback = callback;
    item->delay = 1;
}
