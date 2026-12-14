/* kmc-flags: -g */
#include "offroad_types.h"
/* Table entries are AssetEntry records; flags bit zero skips the transfer. The entry
   address is an integer sum, offset first (&gAssetTable[index] changes the code).
   The length is clamped to the entry, then rounded up to even (possibly one byte past it). */

extern u32 gAssetLastIndex;
extern AssetEntry *gAssetTable;
extern s32 DmaRead(u32, u32, u32, u32);

s32 AssetLoadPart(u32 index, u32 destination, u32 length)
{
    AssetEntry *entry;
    u32 available, size, odd;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index].ram;
    entry = (AssetEntry *)((index << 4) + (unsigned long)gAssetTable);
    available = entry->romEnd - entry->romStart;
    if (length > available) length = available;
    odd = length & 1;
    flags = entry->flags & 1;
    size = length + odd;
    if (flags) return flags;
    return DmaRead(entry->romStart, destination, size, 6);
}
