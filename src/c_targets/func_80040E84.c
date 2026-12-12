/* kmc-flags: -g */
#include "offroad_types.h"

extern s32 gTruckAssetLoaded[12];
extern s32 gTruckAssetIds[];
extern void AssetLoad(s32, s32);

void TruckLoadAsset(s32 channel)
{
    if (channel == 1 || channel == 5 || channel == 8) {
        gTruckAssetLoaded[1] = 0;
        gTruckAssetLoaded[5] = 0;
        gTruckAssetLoaded[8] = 0;
    } else if (channel == 3 || channel == 7 || channel == 9) {
        gTruckAssetLoaded[3] = 0;
        gTruckAssetLoaded[7] = 0;
        gTruckAssetLoaded[9] = 0;
    } else if (channel == 2 || channel == 6 || channel == 10) {
        gTruckAssetLoaded[2] = 0;
        gTruckAssetLoaded[6] = 0;
        gTruckAssetLoaded[10] = 0;
    } else if (channel == 0 || channel == 4 || channel == 11) {
        gTruckAssetLoaded[0] = 0;
        gTruckAssetLoaded[4] = 0;
        gTruckAssetLoaded[11] = 0;
    }
    gTruckAssetLoaded[channel] = 1;
    AssetLoad(gTruckAssetIds[channel], 0);
}

void AssetLoadFrontEndBankF(void)
{
    AssetLoad(15, 0);
}

void AssetLoadFrontEndBankE(void)
{
    AssetLoad(14, 0);
}
