/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"
/* Table entries are AssetEntry records; flags bit zero skips the transfer. The entry
   address is an integer sum, offset first (&gAssetTable[index] changes the code). */

s32 AssetLoad(u32 index, u32 destination)
{
    AssetEntry *entry;
    u32 length;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index].ram;
    entry = (AssetEntry *)((index << 4) + (unsigned long)gAssetTable);
    length = entry->romEnd - entry->romStart;
    flags = entry->flags & 1;
    if (flags) return flags;
    return DmaRead(entry->romStart, destination, length, 6);
}
