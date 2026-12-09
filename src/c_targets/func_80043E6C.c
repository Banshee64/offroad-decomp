/* kmc-flags: -g */
#include "offroad_types.h"
/* Take a free item, make its successor the active head and link it after the current item. */

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *TaskCreate(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *TaskCreateAfter(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = TaskCreate(callback, mask);
    if (item != 0) {
        activeSchedulerItemHead = item->next;
        item->next = currentSchedulerItem->next;
        currentSchedulerItem->next = item;
        return item;
    }
    return 0;
}
