/* kmc-flags: -g */
#include "offroad_types.h"

extern OffroadSchedulerItem *currentSchedulerItem;
extern void func_80043FF0(void);
extern void func_80043FBC(int, int);

void func_80043DBC(void) {
    for (;;) {
        currentSchedulerItem->callback();
        if (currentSchedulerItem->delay < 0)
            func_80043FF0();
        if (currentSchedulerItem->delay != 0) {
            func_80043FBC(0, currentSchedulerItem->delay);
        }
    }
}
