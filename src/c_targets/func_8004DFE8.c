/* kmc-flags: -g */
#include "offroad_types.h"
/* Table entries are {source, end, default destination, flags}; bit zero skips transfer. */

extern u32 D_800839A0, *D_800839A4;
extern s32 func_8004EBF0(u32, u32, u32, u32);

s32 func_8004DFE8(u32 index, u32 destination)
{
    u32 *entry, length;
    s32 flags;

    if (index > D_800839A0) return -1;
    if (!destination) destination = D_800839A4[index * 4 + 2];
    entry = (u32 *)((index << 4) + (unsigned long)D_800839A4);
    length = entry[1] - entry[0];
    flags = entry[3] & 1;
    if (flags) return flags;
    return func_8004EBF0(entry[0], destination, length, 6);
}
