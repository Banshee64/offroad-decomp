/* kmc-flags: -g */
#include "offroad_types.h"
/* kmc-rodata: 0x80087B28 44 */

extern u8 gPakFs[][104];
extern s32 PakRepairId(void *);

/* Map the Controller Pak status for `port` to the game's pak result code. */
s32 PakCheckRepair(s32 port)
{
    switch (PakRepairId(gPakFs[port])) {
    case 0:
        return 0;
    case 2:
        return 5;
    case 3:
    case 4:
        return 6;
    case 10:
        return 2;
    default:
        return 1;
    }
}
