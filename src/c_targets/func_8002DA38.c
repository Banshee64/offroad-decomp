/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern s32 gPathLeaderStarted;
extern s32 gPathLeaderDone;

/* One-shot task: clear the path leader started/done flags and end. */
void TrackResetPathFlagsTask(void)
{
    u32 *context = TASK_CTX(u32);

    gPathLeaderStarted = 0;
    gPathLeaderDone = 0;
    TaskSetNext(context[1], -1);
}
