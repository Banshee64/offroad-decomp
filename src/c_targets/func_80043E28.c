#include "offroad_scheduler_matching.h"

extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);
extern void func_80043DBC(void);

OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback callback, u32 mask) {
    SCHEDULER_RESULT(OffroadSchedulerItem *, item);
    item = func_80043CF0(callback, mask);
    if (item == 0) {
        item = 0;
        goto done;
    }
    item->callback = callback;
    item->context.ra = func_80043DBC;
done:
    SCHEDULER_RETURN_BARRIER(item);
    return item;
}
SCHEDULER_RETURN_TAIL();
