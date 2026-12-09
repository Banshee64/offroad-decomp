/* kmc-flags: -g */
#include "offroad_types.h"
/* Table entries are {source, end, default destination, flags}; bit zero skips transfer. */

extern u32 gAssetLastIndex, *gAssetTable;
extern s32 DmaRead(u32, u32, u32, u32);

s32 AssetLoad(u32 index, u32 destination)
{
    u32 *entry, length;
    s32 flags;

    if (index > gAssetLastIndex) return -1;
    if (!destination) destination = gAssetTable[index * 4 + 2];
    entry = (u32 *)((index << 4) + (unsigned long)gAssetTable);
    length = entry[1] - entry[0];
    flags = entry[3] & 1;
    if (flags) return flags;
    return DmaRead(entry[0], destination, length, 6);
}
