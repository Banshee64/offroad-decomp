/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
/* osMotorInit (Rumble Pak) on the SI queue. */
s32 RumbleInit(OSPfs *pfs, u32 channel) {
    int result = osMotorInit(&gSiQueue, pfs, channel);
    return result;
}
