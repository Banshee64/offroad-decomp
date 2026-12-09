/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 gGameMode, gPlayerRacers, gNumRacers;
extern u8 gRacers[];
extern u8 D_80103C24[];

/* Reports whether the given player (single-player mode) or any active racer
   has reached the threshold score. */
s32 RaceAnyPlayerAtSector(s32 threshold)
{
    s32 i;
    u32 offset;
    s32 limit;

    if (gGameMode == 1) {
        return *(s32 *)(D_80103C24 + gPlayerRacers * 756) >= threshold;
    }
    i = 0;
    if (i < gNumRacers) {
        limit = gNumRacers;
        offset = 0;
        do {
            if ((*(u32 *)(gRacers + offset) & 1) && *(s32 *)(D_80103C24 + offset) >= threshold) {
                return 1;
            }
            i++;
            offset += 756;
        } while (i < limit);
    }
    return 0;
}
