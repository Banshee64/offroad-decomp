/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u32 flags;
    u8 pad04[0x50];
    s32 progress;
    u8 pad58[756 - 0x58];
} RaceEntry;
extern s32 gGameMode, gPlayerRacers, gNumRacers;
extern RaceEntry gRacers[];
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
