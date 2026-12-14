/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u8 gSiQueue[];
extern int osMotorInit(void *, void *, u32);
/* osMotorInit (Rumble Pak) on the SI queue. */
int RumbleInit(void *pfs, u32 channel) {
    int result = osMotorInit(gSiQueue, pfs, channel);
    return result;
}
