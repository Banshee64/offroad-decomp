#include "offroad_names.h"
extern int gTruckAssetLoaded[12];
void TruckAssetsClear(void) {
    int i;
    for (i = 11; i >= 0; i--) gTruckAssetLoaded[i] = 0;
}
