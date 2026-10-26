/* kmc-flags: -g */
#include "offroad_types.h"
/* Take a free item and link it after the current item; null when none is free. */

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *func_80043D68(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item = func_80043CF0(entry, mask);
    if (item == 0) return 0;
    activeSchedulerItemHead->next = item->next;
    item->next = currentSchedulerItem->next;
    currentSchedulerItem->next = item;
    return item;
}
