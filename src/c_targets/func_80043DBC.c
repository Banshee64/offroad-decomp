/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;
extern void TaskExit(void);
extern void TaskWait(int, int);

/* Task body loop: run the current task's callback; a negative delay exits
 * the task, a positive one waits that many frames. */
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
