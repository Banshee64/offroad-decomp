/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

extern OffroadSchedulerContext rootSchedulerContext;
extern void TaskLoadContext(OffroadSchedulerContext *);
void TaskExit(void) {
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    OffroadSchedulerItem *previous = cursor;
    OffroadSchedulerItem *item = currentSchedulerItem;
    while (cursor->next != 0) {
        cursor = cursor->next;
        if (cursor == item) {
            previous->next = cursor->next;
            cursor->next = freeSchedulerItemHead;
            freeSchedulerItemHead = cursor;
            currentSchedulerItem = previous;
            TaskLoadContext(&rootSchedulerContext);
        }
        previous = cursor;
    }
}
