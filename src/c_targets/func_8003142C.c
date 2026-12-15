/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_race.h"

/* Return the slot whose racer record is `model` (0 if none). */
s32 RacerPlayerIndex(Racer *model)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (model == &gRacers[gPlayerRacers[i]]) return i;
    }
    return 0;
}
