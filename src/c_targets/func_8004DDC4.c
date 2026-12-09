/* kmc-flags: -g */
#include "offroad_types.h"
/* Complete both phases before checking duration; yields may change timing globals. */
extern u32 *gCurrentTask, gRumbleOn[];
extern u8 gRumbleFs[][104], gSiQueue[];
extern s16 gRumblePriority[], gRumbleTime[], gRumbleOnTime[], gRumbleOffTime[];
extern s16 gRumbleOnStep[], gRumbleOffStep[], gRumbleOnRepeat[], gRumbleOffRepeat[];
extern s32 func_80060440(void *), func_800602B0(void *), func_800605D0(void *, void *, s32);
extern void TaskWait(u32, s32), TaskExit(void);

void RumbleTask(void)
{
    u32 port = gCurrentTask[5];
    s16 on_count = 0;
    s16 off_count = 0;

    while (gRumbleTime[port] > 0) {
        func_80060440(gRumbleFs[port]);
        gRumbleOn[port] = 1;
        TaskWait(0, gRumbleOnTime[port]);
        gRumbleTime[port] -= gRumbleOnTime[port];
        if (++on_count >= gRumbleOnRepeat[port]) {
            on_count = 0;
            gRumbleOnTime[port] += gRumbleOnStep[port];
        }
        func_800602B0(gRumbleFs[port]);
        gRumbleOn[port] = 0;
        TaskWait(0, gRumbleOffTime[port]);
        gRumbleTime[port] -= gRumbleOffTime[port];
        if (++off_count >= gRumbleOffRepeat[port]) {
            off_count = 0;
            gRumbleOffTime[port] += gRumbleOffStep[port];
        }
    }
    gRumblePriority[port] = -1;
    func_800605D0(gSiQueue, gRumbleFs[port], port);
    func_800602B0(gRumbleFs[port]);
    TaskExit();
}
