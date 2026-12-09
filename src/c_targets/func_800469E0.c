/* kmc-flags: -g */
/* Find the first active player slot referring to this 756-byte model record. */
#include "offroad_types.h"
extern s32 gNumPlayers;
extern u32 gPlayerRacers[];
extern u8 gRacers[];
s32 RacerFindPlayer(u32 object)
{
    s32 i;
    for (i = 0; i < gNumPlayers; i++) {
        if (object == (u32)&gRacers[gPlayerRacers[i] * 756]) return i;
    }
    return -1;
}
