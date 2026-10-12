#include "offroad_types.h"
extern OffroadSchedulerItem *activeSchedulerItemHead;

#ifdef OFFROAD_HOST_TEST
#define OFFROAD_SCHED_REG(type, name, reg) type name
#else
#define OFFROAD_SCHED_REG(type, name, reg) register type name __asm__(reg)
#endif

OffroadSchedulerItem *func_80044278(
    OffroadSchedulerCallback entry, OffroadSchedulerPredicate predicate
) {
    OFFROAD_SCHED_REG(OffroadSchedulerItem **, link, "$16") = &activeSchedulerItemHead;
    OFFROAD_SCHED_REG(OffroadSchedulerCallback, wantedEntry, "$17") = entry;
    OFFROAD_SCHED_REG(OffroadSchedulerPredicate, test, "$18") = predicate;
    OFFROAD_SCHED_REG(int, one, "$19") = 1;
    OffroadSchedulerItem *item;
    while (*link != 0) {
        item = *link;
        if (wantedEntry == item->entry && test(item) == one)
            return item;
        link = &item->next;
    }
    return 0;
}
