/* kmc-flags: -g */
#include "offroad_sound.h"

/* No callers found. */
void MasterVolumeDownTask(void)
{
    MasterVolumeDown();
    MasterVolumeTask();
}
