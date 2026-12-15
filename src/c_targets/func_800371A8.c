/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_race.h"

/* Step the racer's lap: down while flag 0x800 is set (returns 0),
   otherwise up, returning whether it reached gNumLaps. Flag 8 freezes it. */
s32 RacerCountLap(Racer *racer)
{
    s32 flags = racer->flags;

    if (flags & 8) {
        return 0;
    }
    if (flags & 0x800) {
        racer->lap--;
        return 0;
    }
    return ++racer->lap >= gNumLaps;
}
