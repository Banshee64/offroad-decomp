/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"
extern u32 gRumblePresent[], gRumbleOn[];
extern u8 gSiQueue[], gRumbleFs[][104];
extern short gRumblePriority[];
extern int func_800605D0(void *, void *, u32), func_800602B0(void *);
extern void TaskKillClass(u32, u32);
void RumbleStop(int index) {
    u32 id;
    if (!gRumblePresent[index]) {
        gRumbleOn[index] = 0;
    } else {
        func_800605D0(gSiQueue, gRumbleFs[index], index);
        func_800602B0(gRumbleFs[index]);
        id = 0x5A000000 | ((u32)(index + 1) << 16);
        gRumbleOn[index] = 0;
        gRumblePriority[index] = -1;
        TaskKillClass(id, id);
    }
}
