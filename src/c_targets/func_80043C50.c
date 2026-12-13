/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem schedulerItemPool[135];
extern OffroadSchedulerItem *activeSchedulerItemHead, *freeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern int D_800FDC60; /* write-only: cleared here, never read */
extern void func_800698A0(void *, int, int);
extern void TaskSaveContext(OffroadSchedulerContext *);

void TaskInit(void) {
    int i;
    activeSchedulerItemHead = 0;
    freeSchedulerItemHead = schedulerItemPool;
    func_800698A0(schedulerItemPool, sizeof(schedulerItemPool), 0);
    for (i = 0; i < 134; i++) {
        schedulerItemPool[i].next = &schedulerItemPool[i + 1];
    }
    D_800FDC60 = 0;
    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    TaskSaveContext(&rootSchedulerContext);
}
