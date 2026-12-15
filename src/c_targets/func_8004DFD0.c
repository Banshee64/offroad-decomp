/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"


/* Set the asset table and its last valid index. */
void AssetTableSet(AssetEntry *table, u32 lastIndex) {
    gAssetTable = table;
    gAssetLastIndex = lastIndex;
}
