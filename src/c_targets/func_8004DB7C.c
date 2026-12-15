/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
#include "offroad_os.h"
extern u32 gRumbleOn[];
extern short gRumblePriority[];
/* Stop port index's rumble: re-init and stop the motor, end its RumbleTask and
   reset its priority. Without a Rumble Pak only the on flag is cleared. */
void RumbleStop(s32 index) {
    u32 id;
    if (!gRumblePresent[index]) {
        gRumbleOn[index] = 0;
    } else {
        osMotorInit(&gSiQueue, &gRumbleFs[index], index);
        osMotorStop(&gRumbleFs[index]);
        id = 0x5A000000 | ((u32)(index + 1) << 16);
        gRumbleOn[index] = 0;
        gRumblePriority[index] = -1;
        TaskKillClass(id, id);
    }
}
