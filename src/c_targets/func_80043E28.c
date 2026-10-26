/* kmc-flags: -g */
#include "offroad_types.h"
/* Allocate a scheduler item for callback; null when none is free. */

extern OffroadSchedulerItem *func_80043CF0(OffroadSchedulerCallback, u32);
extern void func_80043DBC(void);

OffroadSchedulerItem *func_80043E28(OffroadSchedulerCallback callback, u32 mask) {
    OffroadSchedulerItem *item = func_80043CF0(callback, mask);
    if (item != 0) {
        item->callback = callback;
        item->context.ra = func_80043DBC;
        return item;
    }
    return 0;
}
