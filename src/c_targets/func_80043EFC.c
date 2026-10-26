/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern u32 D_800D4270[16];
extern u32 D_8012C25C;
extern void func_8004D4B8(OffroadSchedulerContext *, OffroadSchedulerContext *);

void func_80043EFC(void) {
    int i;

    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    while (currentSchedulerItem->next != 0) {
        currentSchedulerItem = currentSchedulerItem->next;
        if (--currentSchedulerItem->delay <= 0) {
            currentSchedulerItem->delay = 0;
            D_8012C25C = 0;
            for (i = 15; i >= 0; i--)
                D_800D4270[i] = 0;
            func_8004D4B8(&currentSchedulerItem->context, &rootSchedulerContext);
        }
    }
    currentSchedulerItem = 0;
}
