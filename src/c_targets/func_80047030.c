/* kmc-flags: -g */
#include "offroad_sound.h"

extern s32 gFrameTicks; /* frames since the last update */
extern volatile u32 gPadInputPressed[], gPadInput[]; /* buttons pressed, held */

/* Button 0x200 raises the volume and 0x100 lowers it; holding one repeats
   every 15 frames. */
void MasterVolumeInput(void)
{
    s32 elapsed = (s32)((u32)gMasterVolumeTimer + (u32)gFrameTicks);

    gMasterVolumeTimer = elapsed;
    if (gPadInputPressed[0] & 0x200) {
        gPadInputPressed[0] &= ~0x200U;
        MasterVolumeUp();
    } else if ((gPadInput[0] & 0x200) && elapsed >= 15) {
        MasterVolumeUp();
    } else if (!(gPadInputPressed[0] & 0x100)) {
        MasterVolumeRepeatDown();
    } else {
        /* A new press of 0x100 is cleared but does not lower the volume. */
        gPadInputPressed[0] &= ~0x100U;
    }
}
