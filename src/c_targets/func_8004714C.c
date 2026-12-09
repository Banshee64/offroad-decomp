/* kmc-flags: -g */
#include "offroad_sound.h"

void MasterVolumeDown(void)
{
    s32 old = gMasterVolume;
    s32 min = gMasterVolumeMin;
    s32 volume = old - 8;

    gMasterVolumeTimer = 0;
    if (volume < min) volume = min;
    gMasterVolumeTarget = volume;
    MasterVolumeSet(volume);
}
