/* kmc-flags: -g */
#include "offroad_scene.h"

extern s32 RacerFindPlayer(void *);
extern void RumbleStart(s32, s32, s16, s32, s32, s32, s32, s32, s32);

/* Start a rumble pulse on the racer's controller (if it has one) once
   its airTime reaches 16, stronger the higher it is (capped at 150). */
void RacerRumblePulse(Racer *racer)
{
    s32 port = RacerFindPlayer(racer);
    s32 n;

    if (port != -1 && racer->airTime >= 16) {
        n = racer->airTime - 15;
        n = (n > 150) ? 150 : n;
        n /= 8;
        RumbleStart(port, 60, n + 2, 3, 1, 1, 1, 4, 4);
    }
}
