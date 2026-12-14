/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;

/* First active task started at entry for which predicate returns 1, or 0. */
OffroadSchedulerItem *TaskFindIf(
    OffroadSchedulerCallback entry, OffroadSchedulerPredicate predicate
) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem * result;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (entry == cursor->entry && predicate(cursor) == 1) {
            result = cursor;
            goto found;
        }
    }
    result = 0;
found:
    return result;
}
