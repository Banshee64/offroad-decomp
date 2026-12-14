#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

/* Kill another task: unlink item from the active list and free it (ignored
 * for 0 or the current task). */
void TaskKill(OffroadSchedulerItem *item) {
    OffroadSchedulerItem *cursor;
    OffroadSchedulerItem *next;
    if (item != 0 && item != currentSchedulerItem) {
        cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
        while (cursor->next != 0) {
            next = cursor->next;
            if (item == next) {
                cursor->next = next->next;
                next->next = freeSchedulerItemHead;
                freeSchedulerItemHead = next;
                break;
            }
            cursor = next;
        }
    }
}
