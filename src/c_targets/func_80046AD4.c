/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 RacerFindPlayer(void *);
extern void RumbleStart(s32, s32, s16, s32, s32, s32, s32, s32, s32);

/* Start a rumble pulse on the object's controller (if it has one) once
   its field 0x104 reaches 16, stronger the higher it is (capped at 150). */
void RacerRumblePulse(u8 *obj)
{
    s32 port = RacerFindPlayer(obj);
    s32 n;

    if (port != -1 && *(s32 *)(obj + 0x104) >= 16) {
        n = *(s32 *)(obj + 0x104) - 15;
        n = (n > 150) ? 150 : n;
        n /= 8;
        RumbleStart(port, 60, n + 2, 3, 1, 1, 1, 4, 4);
    }
}
