#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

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
