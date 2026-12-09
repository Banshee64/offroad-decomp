/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 D_8006D068;
extern void RacerAutoSteer(void);

/* Switch a racer to CPU steering (RacerAutoSteer) unless flag 8 is set:
 * clear the 0x40000000 flag (also in D_8006D068 for flag-2 racers) and
 * pick the lane target from the speed field. */
void RacerStartRecovery(u32 *object, s32 base)
{
    if (!(object[0] & 8)) {
        u32 flags;
        float v;

        object[6] = (u32)RacerAutoSteer;
        flags = object[0];
        object[0] = flags & ~0x40000000;
        if (flags & 2) {
            D_8006D068 &= ~0x40000000;
        }
        v = ((float *)object)[58];
        object[12] = base + 10;
        if (v > 0.0f) {
            object[12] = base + 25;
        } else if (v < -19.555555f) {
            object[12] = base - 5;
        }
    }
}
