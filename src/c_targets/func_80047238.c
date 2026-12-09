/* kmc-flags: -g */
#include "offroad_sound.h"

extern u32 *gCurrentTask; /* current scheduler context */
extern OffroadSchedulerItem *TaskFind(void *entry);
extern void TaskExit(void);     /* end this task */
extern void TaskWait(s32, s32); /* wait */
extern void ArcadeStubSet(s32, s32); /* empty */

/* Handle the volume buttons until 60 frames pass without a change. Ends at
   once if the task is already running. */
void MasterVolumeTask(void)
{
    gCurrentTask[2] = (u32)MasterVolumeTask;
    if (TaskFind(MasterVolumeTask) != 0) {
        TaskExit();
    }
    for (;;) {
        if (gMasterVolumeTimer >= 60) {
            TaskExit();
        }
        TaskWait(0, 1);
        MasterVolumeInput();
        ArcadeStubSet(47, gMasterVolume);
    }
}
