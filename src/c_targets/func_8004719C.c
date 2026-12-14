/* kmc-flags: -g */
#include "offroad_sound.h"

/* Buttons held, volatile as in MasterVolumeInput; the volatile load is why retail
   materialises the address and leaves every delay slot empty. */
extern volatile u32 gPadInput[];

/* Lower the volume every 15 frames while button 0x100 is held. */
void MasterVolumeRepeatDown(void)
{
    if ((gPadInput[0] & 0x100) && gMasterVolumeTimer >= 15) MasterVolumeDown();
}
