/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_race.h"
/* Has any human racer (flags bit 0) passed progress threshold? In game mode
 * 1 only the first player's racer is checked. */
s32 RaceAnyPlayerPast(s32 threshold)
{
    s32 i;
    if (gGameMode == 1) {
        return threshold < gRacers[gPlayerRacers[0]].progress;
    }
    for (i = 0; i < gNumRacers; i++) {
        if ((gRacers[i].flags & 1) && threshold < gRacers[i].progress) {
            return 1;
        }
    }
    return 0;
}
