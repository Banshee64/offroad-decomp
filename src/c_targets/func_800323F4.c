/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gGameMode, gPlayerRacers, gNumRacers;
extern Racer gRacers[];
s32 RaceAnyPlayerPast(s32 threshold)
{
    s32 i;
    if (gGameMode == 1) {
        return threshold < gRacers[gPlayerRacers].progress;
    }
    for (i = 0; i < gNumRacers; i++) {
        if ((gRacers[i].flags & 1) && threshold < gRacers[i].progress) {
            return 1;
        }
    }
    return 0;
}
