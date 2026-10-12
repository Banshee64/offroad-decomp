#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead, *currentSchedulerItem;
extern OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback, u32);

OffroadSchedulerItem *func_80043E6C(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = func_80043E28(callback, mask);
    SCHEDULER_RESULT(OffroadSchedulerItem *, result);
    if (item == 0) {
        result = 0;
        goto done;
    }
    activeSchedulerItemHead = item->next;
    item->next = currentSchedulerItem->next;
    currentSchedulerItem->next = item;
    result = item;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
