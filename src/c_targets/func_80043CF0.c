#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *freeSchedulerItemHead;
extern void *gTaskGp;

/* Take a free task item, push it on the active list and prepare it to start
 * at entry (class mask, stack and frame at the end of the item, gp). Returns
 * 0 when the pool is empty. */
OffroadSchedulerItem *TaskCreateRaw(OffroadSchedulerCallback entry, u32 mask) {
    OffroadSchedulerItem *item;
    if (freeSchedulerItemHead != 0) {
        item = freeSchedulerItemHead;
        freeSchedulerItemHead = item->next;
        if (activeSchedulerItemHead != 0)
            item->next = activeSchedulerItemHead;
        else
            item->next = 0;
        activeSchedulerItemHead = item;
        item->delay = 0;
        item->classMask = mask;
        item->entry = entry;
        item->context.sp = item + 1;
        item->context.fp = item + 1;
        item->context.ra = entry;
        item->context.gp = gTaskGp;
        return item;
    }
    return 0;
}
