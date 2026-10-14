/* kmc-flags: -g */
#include "offroad_types.h"
/* kmc-rodata: 0x80087B28 44 */

extern u8 D_800D5328[][104];
extern s32 func_8004D8BC(void *);

/* Map the Controller Pak status for `port` to the game's pak result code. */
s32 func_8004E7D4(s32 port)
{
    switch (func_8004D8BC(D_800D5328[port])) {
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
