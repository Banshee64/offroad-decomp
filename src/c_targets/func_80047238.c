/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_race.h"

extern void TaskExit(void);     /* end this task */

/* Handle the volume buttons until 60 frames pass without a change. Ends at
   once if the task is already running. */
void MasterVolumeTask(void)
{
    TASK_CTX(u32)[2] = (u32)MasterVolumeTask;
    if (TaskFind(MasterVolumeTask) != 0) {
        TaskExit();
    }
    for (;;) {
        if (gMasterVolumeTimer >= 60) {
            TaskExit();
        }
        TaskWait(0, 1);
        MasterVolumeInput();
        ArcadeStubSet(ARCADE_VOLUME, gMasterVolume);
    }
}
