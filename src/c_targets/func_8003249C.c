/* kmc-flags: -g */
#include "offroad_types.h"
/* Is any active racer's progress strictly between lower and upper (only the viewed racer in mode 1)? */

typedef struct Racer {
    u32 flags;
    u8 unk4[0x54 - 0x4];
    s32 progress;
    u8 unk58[0x2F4 - 0x58];
} Racer; /* 0x2F4 bytes */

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
