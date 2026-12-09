/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 pad0[0x18];
    s32 controlFunc;
    u8 pad1C[0x20 - 0x1C];
    float steer;
    u8 pad24[0x30 - 0x24];
    s32 controlTimer;
    u8 pad34[0x2F4 - 0x34];
} Racer; /* 0x2F4 bytes */

/* Damp racer->steer by 0.8 while controlTimer is clear; once its magnitude
   drops below 0.1, zero it and clear controlFunc. */
void RacerStopControlStep(Racer *racer)
{
    if (racer->controlTimer == 0) {
        float v = racer->steer * 0.8f;

        racer->steer = v;
        if ((v < 0.0f ? -v : v) < 0.1f) {
            racer->steer = 0.0f;
            racer->controlFunc = 0;
        }
    }
}
