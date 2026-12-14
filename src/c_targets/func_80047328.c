/* kmc-flags: -g */
#include "offroad_sound.h"

/* Lower the master volume by one unless it is already 0. */
void MasterVolumeFadeStep(void)
{
    if (gMasterVolume != 0) {
        MasterVolumeSet(gMasterVolume - 1);
    }
}
