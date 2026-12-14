#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

/* Kill every task other than the current one whose class mask matches value
 * under mask. */
void TaskKillClass(u32 value, u32 mask) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem *previous;
    value &= mask;
    while (cursor->next != 0) {
        previous = cursor;
        cursor = cursor->next;
        if (value == (cursor->classMask & mask) && cursor != currentSchedulerItem) {
            previous->next = cursor->next;
            cursor->next = freeSchedulerItemHead;
            freeSchedulerItemHead = cursor;
            cursor = previous;
        }
    }
}
