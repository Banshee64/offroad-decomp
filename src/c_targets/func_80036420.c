/* kmc-flags: -g */
#include "offroad_race.h"
extern AnnouncerCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void AnnouncerPickLine(void);

/* Scheduler step: clear the announcer state, then continue at AnnouncerPickLine. */
void AnnouncerTask(void)
{
    gCurrentTask->altIndex = 0;
    gCurrentTask->voice = 0;
    gCurrentTask->line = 0;
    gCurrentTask->lineTicks = 0;
    gCurrentTask->cooldown = 0;
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
