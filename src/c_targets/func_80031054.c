/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"
#include "offroad_draw.h"
extern RacerTruckModel gTruckModels[12];
extern void VehObjPoolInit(void), TruckAssetsClear(void);

/* Spawn one object per id (loading its shared asset once), then run the
   first four default ids. */
void RacerSpawnTruckObjs(s32 *ids, s32 count)
{
    s32 i, n;
    u32 id;
    u32 cached;
    RacerBody *object;

    for (i = 11; i >= 0; i--) gTruckModels[i].imageBase = 0;
    VehObjPoolInit();
    TruckAssetsClear();
    for (i = 0; i < count; i++) {
        id = ids[i];
        TruckLoadAsset(id);
        object = VehObjAlloc((u32 *)gTruckModels[id].bodyTemplate);
        if (!gTruckModels[id].imageBase)
            gTruckModels[id].paletteBase = AssetDescUnpack((SheetDesc *)gTruckModels[id].sheet, &gTruckModels[id].imageBase);
        object->paletteBase = gTruckModels[id].paletteBase;
        cached = gTruckModels[id].imageBase;
        object->tag = (i << 16) | 0x2000;
        object->progress = 0;
        object->kind = id;
        object->imageBase = cached;
        gRacerObjs[i] = object;
    }
    TruckAssetsClear();
    n = 4;
    if (count < 4) n = count;
    for (i = 0; i < n; i++) TruckLoadAsset(gRacerTrucks[i]);
}
