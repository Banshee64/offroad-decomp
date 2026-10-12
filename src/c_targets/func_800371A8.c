/* kmc-flags: -g */
#include "offroad_types.h"
extern u16 D_801001EC;

/* Step the counter at +0x68: down while flag 0x800 is set (returns 0),
   otherwise up, returning whether it reached D_801001EC. Flag 8 freezes it. */
s32 func_800371A8(s32 *record)
{
    s32 flags = record[0];

    if (flags & 8) {
        return 0;
    }
    if (flags & 0x800) {
        record[26]--;
        return 0;
    }
    return ++record[26] >= D_801001EC;
}
