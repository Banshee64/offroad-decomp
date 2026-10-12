#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *currentSchedulerItem;
extern void func_80043FF0(void);
extern void func_80043FBC(int, int);

void func_80043DBC(void) {
    /* Preserve the ROM's unreachable epilogue without hand-writing its code. */
    __asm__ volatile("# retained return label %0" : : "i"(&&return_tail));
    for (;;) {
        currentSchedulerItem->callback();
        if (currentSchedulerItem->delay < 0)
            func_80043FF0();
        if (currentSchedulerItem->delay != 0) {
            func_80043FBC(0, currentSchedulerItem->delay);
        }
    }
return_tail:
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
