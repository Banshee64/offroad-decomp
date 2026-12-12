/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSiQueue[];
extern int osMotorInit(void *, void *, u32);
int RumbleInit(void *a, u32 b) {
    int result = osMotorInit(gSiQueue, a, b);
    return result;
}
