/* kmc-flags: -g */
#include "offroad_types.h"

extern int gAssetLastIndex, gAssetTable;

void AssetTableSet(int first, int second) {
    gAssetTable = first;
    gAssetLastIndex = second;
}
