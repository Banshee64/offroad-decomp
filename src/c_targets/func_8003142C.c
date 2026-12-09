/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 gNumPlayers, gPlayerRacers[];
extern Racer gRacers[];

/* Return the slot whose racer record is `model` (0 if none). */
s32 RacerPlayerIndex(Racer *model)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (model == &gRacers[gPlayerRacers[i]]) return i;
    }
    return 0;
}
