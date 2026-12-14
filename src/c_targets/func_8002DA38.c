/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern s32 gPathLeaderStarted;
extern s32 gPathLeaderDone;
extern void TaskSetNext(u32 callback, s32 delay);

/* One-shot task: clear the path leader started/done flags and end. */
void TrackResetPathFlagsTask(void)
{
    u32 *context = gCurrentTask;

    gPathLeaderStarted = 0;
    gPathLeaderDone = 0;
    TaskSetNext(context[1], -1);
}
