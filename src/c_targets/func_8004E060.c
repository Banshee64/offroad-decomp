/* kmc-flags: -g */
#include "offroad_types.h"
/* Table entries are {source, end, default destination, flags}; bit zero skips transfer.
   The length is clamped to the entry, then rounded up to even (possibly one byte past it). */

extern u32 gAssetLastIndex, *gAssetTable;
extern s32 DmaRead(u32, u32, u32, u32);

s32 AssetLoadPart(u32 index, u32 destination, u32 length)
{
    u32 *entry, available, size, odd;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index * 4 + 2];
    entry = (u32 *)((index << 4) + (unsigned long)gAssetTable);
    available = entry[1] - entry[0];
    if (length > available) length = available;
    odd = length & 1;
    flags = entry[3] & 1;
    size = length + odd;
    if (flags) return flags;
    return DmaRead(entry[0], destination, size, 6);
}
