/* kmc-flags: -g */
#include "offroad_types.h"
/* Complete both phases before checking duration; yields may change timing globals. */
extern u32 *gCurrentTask, gRumbleOn[];
extern u8 gRumbleFs[][104], gSiQueue[];
extern s16 gRumblePriority[], gRumbleTime[], gRumbleOnTime[], gRumbleOffTime[];
extern s16 gRumbleOnStep[], gRumbleOffStep[], gRumbleOnRepeat[], gRumbleOffRepeat[];
extern s32 osMotorStart(void *), osMotorStop(void *), osMotorInit(void *, void *, s32);
extern void TaskWait(u32, s32), TaskExit(void);

/* Rumble task for the port in word 5: alternate motor on and off for the on/off
   times (each grows by its step every repeat-count pulses) until the duration
   runs out, then reset the priority and stop the motor. */
void RumbleTask(void)
{
    u32 port = gCurrentTask[5];
    s16 on_count = 0;
    s16 off_count = 0;

    while (gRumbleTime[port] > 0) {
        osMotorStart(gRumbleFs[port]);
        gRumbleOn[port] = 1;
        TaskWait(0, gRumbleOnTime[port]);
        gRumbleTime[port] -= gRumbleOnTime[port];
        if (++on_count >= gRumbleOnRepeat[port]) {
            on_count = 0;
            gRumbleOnTime[port] += gRumbleOnStep[port];
        }
        osMotorStop(gRumbleFs[port]);
        gRumbleOn[port] = 0;
        TaskWait(0, gRumbleOffTime[port]);
        gRumbleTime[port] -= gRumbleOffTime[port];
        if (++off_count >= gRumbleOffRepeat[port]) {
            off_count = 0;
            gRumbleOffTime[port] += gRumbleOffStep[port];
        }
    }
    gRumblePriority[port] = -1;
    osMotorInit(gSiQueue, gRumbleFs[port], port);
    osMotorStop(gRumbleFs[port]);
    TaskExit();
}
