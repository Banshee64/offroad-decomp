/* kmc-flags: -g */
#include "offroad_types.h"
extern s32 D_80102210, D_800D5310, D_80101B1C;
extern u8 D_80103BF0[];
extern u8 D_80103C24[];

/* Reports whether the given player (single-player mode) or any active racer
   has reached the threshold score. */
s32 func_80032560(s32 threshold)
{
    s32 i;
    u32 offset;
    s32 limit;

    if (D_80102210 == 1) {
        return *(s32 *)(D_80103C24 + D_800D5310 * 756) >= threshold;
    }
    i = 0;
    if (i < D_80101B1C) {
        limit = D_80101B1C;
        offset = 0;
        do {
            if ((*(u32 *)(D_80103BF0 + offset) & 1) && *(s32 *)(D_80103C24 + offset) >= threshold) {
                return 1;
            }
            i++;
            offset += 756;
        } while (i < limit);
    }
    return 0;
}
