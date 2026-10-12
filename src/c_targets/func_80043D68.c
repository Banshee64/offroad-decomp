#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *func_80043D68(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item = func_80043CF0(entry, mask);
    SCHEDULER_RESULT(OffroadSchedulerItem *, result);
    result = 0;
    if (item != 0) {
        OffroadSchedulerItem *next;
        /* Preserve the node store, not the head-pointer store used by 80043E6C. */
        activeSchedulerItemHead->next = item->next;
        next = currentSchedulerItem->next;
        result = item;
#ifndef OFFROAD_HOST_TEST
        /* Keep the item base distinct from the v0 return-value copy. */
        __asm__ volatile("" : "=r"(item) : "0"(item));
#endif
        item->next = next;
        currentSchedulerItem->next = result;
    }
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
