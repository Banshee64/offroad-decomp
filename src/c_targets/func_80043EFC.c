/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern u32 gTaskScratch[16];
extern u32 D_8012C25C;
extern void TaskSwitchContext(OffroadSchedulerContext *, OffroadSchedulerContext *);

/* Run one scheduler pass: for each active task whose delay counts down to 0,
 * clear D_8012C25C and the 16 scratch words and switch to its context; the
 * task switches back when it waits or ends. */
void TaskRunAll(void) {
    int i;

    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    while (currentSchedulerItem->next != 0) {
        currentSchedulerItem = currentSchedulerItem->next;
        if (--currentSchedulerItem->delay <= 0) {
            currentSchedulerItem->delay = 0;
            D_8012C25C = 0;
            for (i = 15; i >= 0; i--)
                gTaskScratch[i] = 0;
            TaskSwitchContext(&currentSchedulerItem->context, &rootSchedulerContext);
        }
    }
    currentSchedulerItem = 0;
}
