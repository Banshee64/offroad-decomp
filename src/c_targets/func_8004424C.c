#include "offroad_types.h"

extern OffroadSchedulerItem *activeSchedulerItemHead;

/* First active task started at entry, or 0. */
OffroadSchedulerItem *TaskFind(void *entry) {
    OffroadSchedulerItem **link;
    OffroadSchedulerItem *item;

    link = &activeSchedulerItemHead;
    while (*link != 0) {
        item = *link;
        if (entry == (void *)item->entry) {
            return item;
        }
        link = &item->next;
    }

    return 0;
}
