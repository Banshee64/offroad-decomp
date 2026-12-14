/* kmc-flags: -g */
#include "offroad_racer.h"
extern s32 RacerFindPlayer(Racer *);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* If racer is a player's, rumble that pad: RumbleStart priority value, duration value / 3. */
void RumbleRacerNitro(Racer *racer, s32 value)
{
    s32 port = RacerFindPlayer(racer);
    if (port != -1) {
        RumbleStart(port, (s16)value, (s16)(value / 3), 2, 1, 1, 1, 1, 1);
    }
}
