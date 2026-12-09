/* kmc-flags: -g */
/* Find the first active player slot referring to this racer record. */
#include "offroad_racer.h"
extern s32 gNumPlayers;
extern u32 gPlayerRacers[];
extern Racer gRacers[];
s32 RacerFindPlayer(u32 object)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (object == (u32)&gRacers[gPlayerRacers[i]]) return i;
    }
    return -1;
}
