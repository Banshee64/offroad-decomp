/* kmc-flags: -g */
#include "offroad_sound.h"

extern void TaskWait(s32, s32); /* wait */
extern void TaskExit(void);     /* end this task */

/* Lower the volume to 0, one step per frame, then stop all sound and put the
   volume back. No callers found. */
void MasterVolumeFadeOutTask(void)
{
    for (;;) {
        MasterVolumeFadeStep();
        if (gMasterVolume != 0) {
            TaskWait(0, 1);
        } else {
            gMasterVolume = gMasterVolumeTarget;
            SoundStopAll();
            TaskExit();
        }
    }
}
