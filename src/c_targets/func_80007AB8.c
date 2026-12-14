/* kmc-flags: -g */
#include "offroad_scene.h"

extern u32 gPadEnableMask;
extern void RacerAutoSteer(Racer *);

/* Switch a racer to CPU steering (RacerAutoSteer) unless flag 8 is set:
 * clear the 0x40000000 flag (also in gPadEnableMask for flag-2 racers) and
 * set controlTimer from base and forwardSpeed. */
void RacerStartRecovery(Racer *racer, s32 base)
{
    if (!(racer->flags & 8)) {
        u32 flags;
        float speed;

        racer->controlFunc = RacerAutoSteer;
        flags = racer->flags;
        racer->flags = flags & ~0x40000000;
        if (flags & 2) {
            gPadEnableMask &= ~0x40000000;
        }
        speed = racer->forwardSpeed;
        racer->controlTimer = base + 10;
        if (speed > 0.0f) {
            racer->controlTimer = base + 25;
        } else if (speed < -19.555555f) {
            racer->controlTimer = base - 5;
        }
    }
}
