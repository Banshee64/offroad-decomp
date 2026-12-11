/* kmc-flags: -g */
#include "offroad_race.h"

/* Unless the racer is flagged 8, mark it 0x10000000 once it holds a nitro
   and report whether its nitro timer has run out. */
s32 RacerRequestNitro(Racer *r)
{
    if (r->flags & 8) {
        return 0;
    }
    if (r->nitroCount <= 0) {
        return 0;
    }
    r->flags |= 0x10000000;
    return r->nitroTimer == 0;
}
