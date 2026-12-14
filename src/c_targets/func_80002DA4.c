/* kmc-flags: -g */
#include "offroad_types.h"
extern void AiAutoShift(u8 *, u8 *);
extern void AiSteer(u8 *);
extern void AiPickLane(u8 *);
extern void AiUpdatePlaceBits(u8 *);
extern void AiThrottle(u8 *);

/* Per-frame AI driving: gears, steering, lane choice, place bits, throttle. */
void AiControl(u8 *racer)
{
    AiAutoShift(racer, racer + 0x20);
    AiSteer(racer);
    AiPickLane(racer);
    AiUpdatePlaceBits(racer);
    AiThrottle(racer);
}
