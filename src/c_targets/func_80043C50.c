#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem schedulerItemPool[135];
extern OffroadSchedulerItem *activeSchedulerItemHead, *freeSchedulerItemHead;
extern OffroadSchedulerItem *currentSchedulerItem;
extern OffroadSchedulerContext rootSchedulerContext;
extern int D_800FDC60;
extern void func_800698A0(void *, int, int);
extern void func_8004D3F4(OffroadSchedulerContext *);

void func_80043C50(void) {
    int i;
    OffroadSchedulerItem *item = schedulerItemPool;
#ifdef OFFROAD_HOST_TEST
    OffroadSchedulerContext *root;
#else
    register OffroadSchedulerContext *root __asm__("$4");
#endif
    activeSchedulerItemHead = 0;
    freeSchedulerItemHead = item;
    func_800698A0(item, sizeof(schedulerItemPool), 0);
    item += 134;
    /* The signed byte offset is the ROM's loop counter. */
    for (i = 133 * sizeof(OffroadSchedulerItem); i >= 0; i -= sizeof(OffroadSchedulerItem)) {
        ((OffroadSchedulerItem *)((char *)schedulerItemPool + i))->next = item;
        item--;
    }
    root = &rootSchedulerContext;
    D_800FDC60 = 0;
    currentSchedulerItem = (OffroadSchedulerItem *)&activeSchedulerItemHead;
    __asm__ volatile("1:" : : "r"(root));
    func_8004D3F4(root);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
