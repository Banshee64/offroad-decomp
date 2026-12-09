/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;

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
