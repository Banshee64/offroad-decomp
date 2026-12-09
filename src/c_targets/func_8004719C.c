/* kmc-flags: -g */
#include "offroad_sound.h"

/* Buttons held, volatile as in func_80047030; the volatile load is why retail
   materialises the address and leaves every delay slot empty. */
extern volatile u32 D_801021FC[];

/* Lower the volume every 15 frames while button 0x100 is held. */
void MasterVolumeRepeatDown(void)
{
    if ((D_801021FC[0] & 0x100) && gMasterVolumeTimer >= 15) MasterVolumeDown();
}
