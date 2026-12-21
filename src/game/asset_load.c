/* Truck and front-end asset loading (0x80040E60-0x80041030).
 * One retail object: a pad word follows it. */
/* module: 0x80040E60 0x80041030 */
/* kmc-flags: -g */
#include "offroad_names.h"
#include "offroad_types.h"
#include "offroad_racer.h"
#include "offroad_os.h"
#include "offroad_scheduler_matching.h"

extern int gTruckAssetLoaded[12];
extern s32 gTruckAssetIds[];

/* Mark all twelve truck assets as not loaded. */
void TruckAssetsClear(void) {
    int i;
    for (i = 11; i >= 0; i--) gTruckAssetLoaded[i] = 0;
}

/* Load truck's asset (gTruckAssetIds) and mark it loaded; the trucks sharing
 * its memory group (1/5/8, 3/7/9, 2/6/10, 0/4/11) are marked unloaded first. */
void TruckLoadAsset(s32 truck)
{
    if (truck == 1 || truck == 5 || truck == 8) {
        gTruckAssetLoaded[1] = 0;
        gTruckAssetLoaded[5] = 0;
        gTruckAssetLoaded[8] = 0;
    } else if (truck == 3 || truck == 7 || truck == 9) {
        gTruckAssetLoaded[3] = 0;
        gTruckAssetLoaded[7] = 0;
        gTruckAssetLoaded[9] = 0;
    } else if (truck == 2 || truck == 6 || truck == 10) {
        gTruckAssetLoaded[2] = 0;
        gTruckAssetLoaded[6] = 0;
        gTruckAssetLoaded[10] = 0;
    } else if (truck == 0 || truck == 4 || truck == 11) {
        gTruckAssetLoaded[0] = 0;
        gTruckAssetLoaded[4] = 0;
        gTruckAssetLoaded[11] = 0;
    }
    gTruckAssetLoaded[truck] = 1;
    AssetLoad(gTruckAssetIds[truck], 0);
}

void AssetLoadFrontEndBankF(void)
{
    AssetLoad(15, 0);
}

void AssetLoadFrontEndBankE(void)
{
    AssetLoad(14, 0);
}

/* Load asset 4, the HUD fonts. */
void AssetLoadHudFonts(void) {
    AssetLoad(4, 0);
}
