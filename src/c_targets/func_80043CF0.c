#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;
extern OffroadSchedulerItem *freeSchedulerItemHead;
extern void *D_80094B58;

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
        item->context.gp = D_80094B58;
        return item;
    }
    return 0;
}
