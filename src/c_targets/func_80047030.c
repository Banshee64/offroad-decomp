/* kmc-flags: -g */
#include "offroad_sound.h"

extern s32 D_800969AC; /* frames since the last update */
extern volatile u32 D_800903BC[], D_801021FC[]; /* buttons pressed, held */

/* Button 0x200 raises the volume and 0x100 lowers it; holding one repeats
   every 15 frames. */
void MasterVolumeInput(void)
{
    s32 elapsed = (s32)((u32)gMasterVolumeTimer + (u32)D_800969AC);

    gMasterVolumeTimer = elapsed;
    if (D_800903BC[0] & 0x200) {
        D_800903BC[0] &= ~0x200U;
        MasterVolumeUp();
    } else if ((D_801021FC[0] & 0x200) && elapsed >= 15) {
        MasterVolumeUp();
    } else if (!(D_800903BC[0] & 0x100)) {
        MasterVolumeRepeatDown();
    } else {
        /* A new press of 0x100 is cleared but does not lower the volume. */
        D_800903BC[0] &= ~0x100U;
    }
}
