/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gRumblePresent[], gRumbleOn[];
extern u8 gSiQueue[], gRumbleFs[][104];
extern short gRumblePriority[];
extern int osMotorInit(void *, void *, u32), osMotorStop(void *);
extern void TaskKillClass(u32, u32);
/* Stop port index's rumble: re-init and stop the motor, end its RumbleTask and
   reset its priority. Without a Rumble Pak only the on flag is cleared. */
void RumbleStop(int index) {
    u32 id;
    if (!gRumblePresent[index]) {
        gRumbleOn[index] = 0;
    } else {
        osMotorInit(gSiQueue, gRumbleFs[index], index);
        osMotorStop(gRumbleFs[index]);
        id = 0x5A000000 | ((u32)(index + 1) << 16);
        gRumbleOn[index] = 0;
        gRumblePriority[index] = -1;
        TaskKillClass(id, id);
    }
}
