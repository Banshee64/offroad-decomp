/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem schedulerItemPool[135];
extern OffroadSchedulerItem *activeSchedulerItemHead, *freeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern int D_800FDC60; /* write-only: cleared here, never read */
extern void MemFill(void *, int, int);
extern void TaskSaveContext(OffroadSchedulerContext *);

/* Reset the task scheduler: clear the 135-item pool (MemFill fill),
 * chain it into the free list, empty the active list, make the list head the
 * current item and save the root context. */
void TaskInit(void) {
    int i;
    activeSchedulerItemHead = 0;
    freeSchedulerItemHead = schedulerItemPool;
    MemFill(schedulerItemPool, sizeof(schedulerItemPool), 0);
    for (i = 0; i < 134; i++) {
        schedulerItemPool[i].next = &schedulerItemPool[i + 1];
    }
    D_800FDC60 = 0;
    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    TaskSaveContext(&rootSchedulerContext);
}
