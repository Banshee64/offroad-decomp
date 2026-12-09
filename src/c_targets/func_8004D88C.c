/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSiQueue[];
extern int func_800605D0(void *, void *, u32);
int RumbleInit(void *a, u32 b) {
    int result = func_800605D0(gSiQueue, a, b);
    return result;
}
