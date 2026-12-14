/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_racer.h"
extern s32 RacerFindPlayer(Racer *);
extern void RumbleStart(s32, s32, s32, s32, s32, s32, s32, s32, s32);

/* If racer is a player's, rumble that pad with duration (s32)(scale * 6) + 5.
 * The duration is computed before the player check. */
void RumbleRacerCollide(Racer *racer, float scale)
{
    s32 port = RacerFindPlayer(racer);
    s32 level = (s32)(scale * 6.0f) + 5;
    if (port != -1) {
        RumbleStart(port, 70, (s16)level, 4, 1, 1, 1, 4, 4);
    }
}
