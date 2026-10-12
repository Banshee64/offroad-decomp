#include "offroad_types.h"

void func_80043EEC(OffroadSchedulerItem *item, OffroadSchedulerCallback callback) {
    item->callback = callback;
    item->delay = 1;
}
