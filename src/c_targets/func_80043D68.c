/* kmc-flags: -g */
#include "offroad_types.h"
/* Take a free item and link it after the current item; null when none is
   free. TaskCreateRaw has just pushed it on the active list, so the first
   store writes item->next onto itself and the item stays at the head as
   well (as in retail; TaskCreateAfter sets the head to item->next). */

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *TaskCreateRaw(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *TaskCreateRawAfter(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item = TaskCreateRaw(entry, mask);
    if (item == 0) return 0;
    activeSchedulerItemHead->next = item->next;
    item->next = currentSchedulerItem->next;
    currentSchedulerItem->next = item;
    return item;
}
