/* kmc-flags: -g */
#include "offroad_types.h"
extern void AiAutoShift(u8 *, u8 *);
extern void AiSteer(u8 *);
extern void AiPickLane(u8 *);
extern void AiUpdatePlaceBits(u8 *);
extern void AiThrottle(u8 *);

void AiControl(u8 *arg0)
{
    AiAutoShift(arg0, arg0 + 0x20);
    AiSteer(arg0);
    AiPickLane(arg0);
    AiUpdatePlaceBits(arg0);
    AiThrottle(arg0);
}
