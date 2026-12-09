/* kmc-flags: -g */
#include "offroad_sound.h"

void MasterVolumeUp(void)
{
    s32 volume = gMasterVolume + 8;

    gMasterVolumeTimer = 0;
    if (volume >= 256) volume = 255;
    gMasterVolumeTarget = volume;
    MasterVolumeSet(volume);
}
