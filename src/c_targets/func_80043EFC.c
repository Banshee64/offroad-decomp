#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern u32 D_800D4270[16];
extern u32 D_8012C25C;
extern void func_8004D4B8(OffroadSchedulerContext *, OffroadSchedulerContext *);

void func_80043EFC(void) {
    int i;
    OffroadSchedulerItem *cursor = (OffroadSchedulerItem *)&activeSchedulerItemHead;
#ifdef OFFROAD_HOST_TEST
    OffroadSchedulerItem *next = cursor->next;
#else
    register OffroadSchedulerItem *next __asm__("$3") = cursor->next;
#endif
    currentSchedulerItem = cursor;
    __asm__ volatile("1:" : : "r"(next));
    if (next != 0) do {
        currentSchedulerItem = currentSchedulerItem->next;
        if (--currentSchedulerItem->delay <= 0) {
            currentSchedulerItem->delay = 0;
            D_8012C25C = 0;
            for (i = 15; i >= 0; i--)
                D_800D4270[i] = 0;
            func_8004D4B8(&currentSchedulerItem->context, &rootSchedulerContext);
        }
    } while (currentSchedulerItem->next != 0);
    currentSchedulerItem = 0;
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
