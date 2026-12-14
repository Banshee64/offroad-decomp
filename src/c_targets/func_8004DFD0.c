/* kmc-flags: -g */
#include "offroad_types.h"

extern int gAssetLastIndex, gAssetTable;

/* Set the asset table and its last valid index. */
void AssetTableSet(int table, int lastIndex) {
    gAssetTable = table;
    gAssetLastIndex = lastIndex;
}
