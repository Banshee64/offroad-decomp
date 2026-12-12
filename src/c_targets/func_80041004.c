/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern void AssetLoad(int index, int dramOverride);

void AssetLoadHudFonts(void) {
    AssetLoad(4, 0);
}
