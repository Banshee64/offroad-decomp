/* kmc-flags: -g */
/* Find the first active player slot referring to this racer record. */
#include "offroad_racer.h"
#include "offroad_race.h"
s32 RacerFindPlayer(Racer *racer)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (racer == &gRacers[gPlayerRacers[i]]) return i;
    }
    return -1;
}
