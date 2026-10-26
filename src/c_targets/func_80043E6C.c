/* kmc-flags: -g */
#include "offroad_types.h"
/* Take a free item, make its successor the active head and link it after the current item. */

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *func_80043E6C(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = func_80043E28(callback, mask);
    if (item != 0) {
        activeSchedulerItemHead = item->next;
        item->next = currentSchedulerItem->next;
        currentSchedulerItem->next = item;
        return item;
    }
    return 0;
}
