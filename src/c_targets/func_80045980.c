/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
#include "offroad_rewards.h"
#include "offroad_race.h"
#include "offroad_draw.h"
/* Race-state reset: clears flags, sets the four HUD buffer pointers and the
   two 4-word slot arrays, then picks the course value. */
extern u32 D_8009636C; /* address of gRumbleOnTime[2..3] (s16 per port), cleared here as one word with the reward state; unclear */
extern u32 D_80102228[8]; /* gRewardShown[1][0] onwards, but [4..7] run past that table (0x80102238..); only cleared here */
extern u32 gPickupSchedules[];
void RaceRewardsReset(void)
{
    s32 i;
    u8 *base = (u8 *)gHudPaletteBase;
    gPickupCount = 0;
    D_8009636C = 0;
    gRewardShowing[1] = 0;
    gRewardShowing[0] = 0;
    gRewardTask[1] = 0;
    gRewardTask[0] = 0;
    gPickupPaletteBases[0] = base + 0x1e0;
    gPickupPaletteBases[1] = base + 0x240;
    gPickupPaletteBases[2] = base + 0x200;
    gPickupPaletteBases[3] = base + 0x260;
    for (i = 0; i < 4; i++) {
        D_80102228[i] = D_80102228[i + 4] = 0;
        
    }
    gPickupSchedule = (PickupEvent *)gPickupSchedules[gTrack]; /* table of schedule addresses */
}
