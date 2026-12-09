/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern void AnnouncerPickLine(void);

/* Scheduler step: clear context words 5..9, then continue at AnnouncerPickLine. */
void AnnouncerTask(void)
{
    gCurrentTask[5] = 0;
    gCurrentTask[6] = 0;
    gCurrentTask[7] = 0;
    gCurrentTask[8] = 0;
    gCurrentTask[9] = 0;
    TaskSetNext((u32)AnnouncerPickLine, 0);
}
