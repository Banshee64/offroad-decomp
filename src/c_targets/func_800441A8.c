#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

OffroadSchedulerItem *func_800441A8(u32 value, u32 mask, OffroadSchedulerPredicate predicate) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    SCHEDULER_RESULT(OffroadSchedulerItem *, result);
    value &= mask;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem &&
            predicate(cursor) == 1) {
            result = cursor;
            goto done;
        }
    }
    result = 0;
done:
    SCHEDULER_RETURN_BARRIER(result);
    return result;
}
SCHEDULER_RETURN_TAIL();
