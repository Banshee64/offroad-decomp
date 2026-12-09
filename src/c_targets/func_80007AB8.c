/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u32 flags;
    u8 pad4[0x18 - 0x4];
    void (*controlFunc)(void);
    u8 pad1C[0x30 - 0x1C];
    s32 controlTimer;
    u8 pad34[0xE8 - 0x34];
    float forwardSpeed;
    u8 padEC[0x2F4 - 0xEC];
} Racer; /* 0x2F4 bytes */

extern u32 gPadEnableMask;
extern void RacerAutoSteer(void);

/* Switch a racer to CPU steering (RacerAutoSteer) unless flag 8 is set:
 * clear the 0x40000000 flag (also in gPadEnableMask for flag-2 racers) and
 * set controlTimer from base and forwardSpeed. */
void RacerStartRecovery(Racer *racer, s32 base)
{
    if (!(racer->flags & 8)) {
        u32 flags;
        float v;

        racer->controlFunc = RacerAutoSteer;
        flags = racer->flags;
        racer->flags = flags & ~0x40000000;
        if (flags & 2) {
            gPadEnableMask &= ~0x40000000;
        }
        v = racer->forwardSpeed;
        racer->controlTimer = base + 10;
        if (v > 0.0f) {
            racer->controlTimer = base + 25;
        } else if (v < -19.555555f) {
            racer->controlTimer = base - 5;
        }
    }
}
