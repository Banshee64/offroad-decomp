/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;
extern void TaskExit(void);
extern void TaskWait(int, int);

void TaskMain(void) {
    for (;;) {
        currentSchedulerItem->callback();
        if (currentSchedulerItem->delay < 0)
            TaskExit();
        if (currentSchedulerItem->delay != 0) {
            TaskWait(0, currentSchedulerItem->delay);
        }
    }
}
