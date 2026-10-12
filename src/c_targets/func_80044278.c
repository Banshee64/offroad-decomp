#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;

OffroadSchedulerItem *func_80044278(
    OffroadSchedulerCallback entry, OffroadSchedulerPredicate predicate
) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    SCHEDULER_RESULT(OffroadSchedulerItem *, result);
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (entry == cursor->entry && predicate(cursor) == 1) {
            result = cursor;
            goto found;
        }
    }
    result = 0;
found:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
