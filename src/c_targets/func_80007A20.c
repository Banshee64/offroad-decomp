/* kmc-flags: -g */
#include "offroad_types.h"
extern s16 gContinuePlayer;
extern volatile u32 gPadInputPressed[];

/* Classify the flag word selected by gContinuePlayer: 0, 1, 2, 3 or -1. */
s32 ContinueReadButton(void)
{
    volatile u32 *flags = &gPadInputPressed[gContinuePlayer];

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
