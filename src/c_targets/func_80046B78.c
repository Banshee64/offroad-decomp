/* kmc-flags: -g */
#include "offroad_racer.h"
#include "offroad_os.h"
/* If racer is a player's, give that pad a short fixed rumble (priority 10, duration 6). */
void RumbleRacerShort(Racer *racer)
{
    s32 port = RacerFindPlayer(racer);
    if (port != -1) RumbleStart(port, 10, 6, 2, 1, 1, 1, 1, 1);
}
