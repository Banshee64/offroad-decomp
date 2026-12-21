/* Truck-select button reading (0x80007A20-0x80007AB0).
 * One retail object: a pad word follows it. */
/* module: 0x80007A20 0x80007AB0 */
/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_race.h"

extern s16 gContinuePlayer;

/* Truck select (overlay 5, 80310254): a direct pick 0-3 from four newly
   pressed menu input flags of player gContinuePlayer, or -1 for none. */
s32 TruckSelectReadButton(void)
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

/* Empty stub. */
void TruckSelectUnused1(void)
{
}

/* Empty; the front-end overlay calls it when it resets its screens. */
void TruckSelectStub(void)
{
}
