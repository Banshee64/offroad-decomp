#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

extern OffroadSchedulerContext rootSchedulerContext;
extern void func_8004D444(OffroadSchedulerContext *);
void func_80043FF0(void) {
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
            func_8004D444(&rootSchedulerContext);
        }
        previous = cursor;
    }
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
