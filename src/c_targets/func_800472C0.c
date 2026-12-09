/* kmc-flags: -g */
#include "offroad_sound.h"

extern void func_80043FBC(s32, s32); /* wait */
extern void func_80043FF0(void);     /* end this task */

/* Lower the volume to 0, one step per frame, then stop all sound and put the
   volume back. No callers found. */
void MasterVolumeFadeOutTask(void)
{
    for (;;) {
        MasterVolumeFadeStep();
        if (gMasterVolume != 0) {
            func_80043FBC(0, 1);
        } else {
            gMasterVolume = gMasterVolumeTarget;
            SoundStopAll();
            func_80043FF0();
        }
    }
}
