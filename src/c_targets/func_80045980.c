/* kmc-flags: -g */
#include "offroad_types.h"
/* Race-state reset: clears flags, sets the four HUD buffer pointers and the
   two 4-word slot arrays, then picks the course value. */
extern u32 gPickupCount, D_8009636C, D_80101F88, gRewardTask;
extern u8 D_800959A1, gRewardShowing;
extern u8 *gHudPaletteBase;
extern u8 *gPickupTexels, *D_8015E644, *D_8015E648, *D_8015E64C;
extern u32 D_80102228[8], gTrack, gPickupSchedules[], gPickupSchedule;
void RaceRewardsReset(void)
{
    s32 i;
    u8 *base = gHudPaletteBase;
    gPickupCount = 0;
    D_8009636C = 0;
    D_800959A1 = 0;
    gRewardShowing = 0;
    D_80101F88 = 0;
    gRewardTask = 0;
    gPickupTexels = base + 0x1e0;
    D_8015E644 = base + 0x240;
    D_8015E648 = base + 0x200;
    D_8015E64C = base + 0x260;
    for (i = 0; i < 4; i++) {
        D_80102228[i] = D_80102228[i + 4] = 0;
        
    }
    gPickupSchedule = gPickupSchedules[gTrack];
}
