/* kmc-flags: -g */
#include "offroad_race.h"

/* Unless the racer is flagged 8, mark it 0x10000000 once it holds a nitro
   and report whether its nitro timer has run out. */
s32 RacerRequestNitro(Racer *racer)
{
    if (racer->flags & 8) {
        return 0;
    }
    if (racer->nitroCount <= 0) {
        return 0;
    }
    racer->flags |= 0x10000000;
    return racer->nitroTimer == 0;
}
