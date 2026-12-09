/* kmc-flags: -g */
#include "offroad_racer.h"

extern s32 gGameMode, gPlayerRacers, gNumRacers;
extern Racer gRacers[];

/* Reports whether the given player (single-player mode) or any active racer
   has reached the threshold section. */
s32 RaceAnyPlayerAtSector(s32 threshold)
{
    s32 i;
    s32 limit;

    if (gGameMode == 1) {
        return gRacers[gPlayerRacers].section >= threshold;
    }
    i = 0;
    if (i < gNumRacers) {
        limit = gNumRacers;
        do {
            if ((gRacers[i].flags & 1) && gRacers[i].section >= threshold) {
                return 1;
            }
            i++;
        } while (i < limit);
    }
    return 0;
}
