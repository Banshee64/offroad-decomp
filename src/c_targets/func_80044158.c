#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

/* First task other than the current one whose class mask matches value under
 * mask, or 0. */
OffroadSchedulerItem *TaskFindClass(u32 value, u32 mask) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    value &= mask;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem)
            return cursor;
    }
    return 0;
}
