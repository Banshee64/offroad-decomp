/* kmc-flags: -g */
#include "offroad_sound.h"

void MasterVolumeFadeStep(void)
{
    if (gMasterVolume != 0) {
        MasterVolumeSet(gMasterVolume - 1);
    }
}
