/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

/* First task other than the current one whose class mask matches value under
 * mask and for which predicate returns 1, or 0. */
OffroadSchedulerItem *TaskFindClassIf(u32 value, u32 mask, OffroadSchedulerPredicate predicate) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem *result;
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
    return result;
}
