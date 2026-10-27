/* kmc-flags: -g */
#include "offroad_types.h"
/* Table entries are {source, end, default destination, flags}; bit zero skips transfer.
   The length is clamped to the entry, then rounded up to even (possibly one byte past it). */

extern u32 D_800839A0, *D_800839A4;
extern s32 func_8004EBF0(u32, u32, u32, u32);

s32 func_8004E060(u32 index, u32 destination, u32 length)
{
    u32 *entry, available, size, odd;
    s32 flags;

    if (index > D_800839A0) return -1;
    if (!destination) destination = D_800839A4[index * 4 + 2];
    entry = (u32 *)((index << 4) + (unsigned long)D_800839A4);
    available = entry[1] - entry[0];
    if (length > available) length = available;
    odd = length & 1;
    flags = entry[3] & 1;
    size = length + odd;
    if (flags) return flags;
    return func_8004EBF0(entry[0], destination, size, 6);
}
