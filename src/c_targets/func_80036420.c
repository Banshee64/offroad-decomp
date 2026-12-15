/* kmc-flags: -g */
#include "offroad_race.h"
extern void AnnouncerPickLine(void);

/* Scheduler step: clear the announcer state, then continue at AnnouncerPickLine. */
void AnnouncerTask(void)
{
    TASK_CTX(AnnouncerCtx)->altIndex = 0;
    TASK_CTX(AnnouncerCtx)->voice = 0;
    TASK_CTX(AnnouncerCtx)->line = 0;
    TASK_CTX(AnnouncerCtx)->lineTicks = 0;
    TASK_CTX(AnnouncerCtx)->cooldown = 0;
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
