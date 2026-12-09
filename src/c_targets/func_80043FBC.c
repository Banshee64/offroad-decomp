/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerItem *freeSchedulerItemHead;

extern OffroadSchedulerContext rootSchedulerContext;
extern void TaskSwitchContext(OffroadSchedulerContext *, OffroadSchedulerContext *);
void TaskWait(int unused, int delay) {
    currentSchedulerItem->delay = delay;
    TaskSwitchContext(&rootSchedulerContext, &currentSchedulerItem->context);
}
