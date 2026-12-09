/* kmc-flags: -g */
#include "offroad_types.h"
extern s16 D_8006DA14;
extern volatile u32 gPadInputPressed[];

/* Classify the flag word selected by D_8006DA14: 0, 1, 2, 3 or -1. */
s32 func_80007A20(void)
{
    volatile u32 *flags = &gPadInputPressed[D_8006DA14];

    if (*flags & 0x20000000) {
        return 0;
    }
    if (*flags & 0x20000) {
        return 1;
    }
    if (*flags & 0x10000000) {
        return 2;
    }
    return (*flags & 0x700000) ? 3 : -1;
}
