/* kmc-flags: -g */
#include "offroad_sound.h"

/* Raise the master volume by 8 (at most 255), restart the repeat timer and
   make the new volume the fade target. */
void MasterVolumeUp(void)
{
    s32 volume = gMasterVolume + 8;

    gMasterVolumeTimer = 0;
    if (volume >= 256) volume = 255;
    gMasterVolumeTarget = volume;
    MasterVolumeSet(volume);
}
