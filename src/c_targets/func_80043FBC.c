/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

extern OffroadSchedulerContext rootSchedulerContext;
extern void func_8004D4B8(OffroadSchedulerContext *, OffroadSchedulerContext *);
void func_80043FBC(int unused, int delay) {
    currentSchedulerItem->delay = delay;
    func_8004D4B8(&rootSchedulerContext, &currentSchedulerItem->context);
}
