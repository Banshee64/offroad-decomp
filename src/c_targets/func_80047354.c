/* kmc-flags: -g */
#include "offroad_sound.h"

extern void func_80043FBC(s32, s32); /* wait */
extern void func_80043FF0(void);     /* end this task */

/* Raise the volume to its target, one step per frame. No callers found. */
void MasterVolumeFadeInTask(void)
{
    for (;;) {
        MasterVolumeSet(gMasterVolume + 1);
        if (gMasterVolume < gMasterVolumeTarget) {
            func_80043FBC(0, 1);
        } else {
            MasterVolumeSet(gMasterVolumeTarget);
            func_80043FF0();
        }
    }
}
