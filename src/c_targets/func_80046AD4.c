/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x104];
    s32 unk104;
} Racer;

extern s32 RacerFindPlayer(void *);
extern void RumbleStart(s32, s32, s16, s32, s32, s32, s32, s32, s32);

/* Start a rumble pulse on the racer's controller (if it has one) once
   its unk104 reaches 16, stronger the higher it is (capped at 150). */
void RacerRumblePulse(Racer *racer)
{
    s32 port = RacerFindPlayer(racer);
    s32 n;

    if (port != -1 && racer->unk104 >= 16) {
        n = racer->unk104 - 15;
        n = (n > 150) ? 150 : n;
        n /= 8;
        RumbleStart(port, 60, n + 2, 3, 1, 1, 1, 4, 4);
    }
}
