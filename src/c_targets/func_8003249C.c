/* kmc-flags: -g */
#include "offroad_racer.h"
/* Is any human racer's progress strictly between lower and upper (only the
   first player's racer in game mode 1)? */

extern s32 gGameMode, gPlayerRacers, gNumRacers;
extern Racer gRacers[];
s32 RaceAnyPlayerBetween(s32 lower, s32 upper)
{
    s32 i;
    s32 value;
    s32 progress;
    if (gGameMode == 1) {
        progress = gRacers[gPlayerRacers].progress;
        value = 0;
        if (lower < progress) value = progress < upper;
        return value;
    }
    for (i = 0; i < gNumRacers; i++) {
        if (gRacers[i].flags & 1) {
            value = gRacers[i].progress;
            if (lower < value) {
                if (value < upper) return 1;
            }
        }
    }
    return 0;
}
