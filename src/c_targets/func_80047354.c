/* kmc-flags: -g */
#include "offroad_sound.h"

extern void TaskWait(s32, s32); /* wait */
extern void TaskExit(void);     /* end this task */

/* Raise the volume to its target, one step per frame. No callers found. */
void MasterVolumeFadeInTask(void)
{
    for (;;) {
        MasterVolumeSet(gMasterVolume + 1);
        if (gMasterVolume < gMasterVolumeTarget) {
            TaskWait(0, 1);
        } else {
            MasterVolumeSet(gMasterVolumeTarget);
            TaskExit();
        }
    }
}
