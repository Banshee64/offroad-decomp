/* kmc-flags: -g */
#include "offroad_object.h"
/* Priority-gated per-port rumble task creation (the task's player word holds
   the port for RumbleTask); all stored timing fields wrap to 16 bits. */
extern u32 gRumblePresent[], gGameMode;
extern s16 gRumblePriority[], gRumbleTime[], gRumbleOnTime[], gRumbleOffTime[];
extern s16 gRumbleOnStep[], gRumbleOffStep[], gRumbleOnRepeat[], gRumbleOffRepeat[];
extern void TaskKillClass(u32, u32), RumbleTask(void);
extern PlayerTask *TaskCreateRaw(u32, u32);
void RumbleStart(u32 slot, s16 priority, s16 duration, s16 on_time, u16 off_time, u16 on_delta, u16 off_delta, u16 on_repeat, u16 off_repeat)
{
    u32 tag;
    PlayerTask *task;
    if (gRumblePresent[slot] && priority >= gRumblePriority[slot] && gGameMode != 1) {
        tag = ((slot + 1) << 16) | 0x5A000000;
        TaskKillClass(tag, tag);
        task = TaskCreateRaw((u32)(unsigned long)RumbleTask, tag);
        if (task) {
            task->player = slot;
            gRumblePriority[slot] = priority;
            gRumbleTime[slot] = duration;
            gRumbleOnTime[slot] = on_time;
            gRumbleOffTime[slot] = off_time;
            gRumbleOnStep[slot] = on_delta;
            gRumbleOffStep[slot] = off_delta;
            gRumbleOnRepeat[slot] = on_repeat;
            gRumbleOffRepeat[slot] = off_repeat;
        }
    }
}
