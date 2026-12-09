/* kmc-flags: -g */
#include "offroad_types.h"
/* Allocate a scheduler item for callback; null when none is free. */

extern OffroadSchedulerItem *TaskCreateRaw(OffroadSchedulerCallback, u32);
extern void TaskMain(void);

OffroadSchedulerItem *TaskCreate(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = TaskCreateRaw(callback, mask);
    if (item != 0) {
        item->callback = callback;
        item->context.ra = TaskMain;
        return item;
    }
    return 0;
}
