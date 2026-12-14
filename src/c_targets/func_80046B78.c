/* kmc-flags: -g */
#include "offroad_dma_matching.h"
extern s32 RacerFindPlayer(s32);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);
/* If racer is a player's, give that pad a short fixed rumble (priority 10, duration 6). */
void RumbleRacerShort(s32 racer)
{
    s32 port = RacerFindPlayer(racer);
    if (port != -1) RumbleStart(port, 10, 6, 2, 1, 1, 1, 1, 1);
}
