/* kmc-flags: -g */
#include "offroad_scheduler_matching.h"

extern void AssetLoad(int index, int dramOverride);

/* Load asset 4, the HUD fonts. */
void AssetLoadHudFonts(void) {
    AssetLoad(4, 0);
}
