/* kmc-flags: -g */
#include "offroad_types.h"
typedef struct {
    u32 resource;
    u32 file;
    u32 loaded;
    u32 cache;
} LoadEntry;
extern LoadEntry gTruckModels[12];
typedef struct {
    u8 unk00[0x18];
    u32 tag;
    u32 id;
    u32 unk20;
    u8 unk24[0x4C - 0x24];
    u32 asset;
    u32 cache;
} SpawnObject;
extern SpawnObject *gRacerObjs[];
extern u32 gRacerTrucks[];
extern void VehObjPoolInit(void), TruckAssetsClear(void), TruckLoadAsset(u32);
extern SpawnObject *VehObjAlloc(u32);
extern u32 AssetDescUnpack(u32, u32 *);

/* Spawn one object per id (loading its shared asset once), then run the
   first four default ids. */
void RacerSpawnTruckObjs(u32 *ids, s32 count)
{
    s32 i, n;
    u32 id;
    u32 cached;
    SpawnObject *object;

    for (i = 11; i >= 0; i--) gTruckModels[i].cache = 0;
    VehObjPoolInit();
    TruckAssetsClear();
    for (i = 0; i < count; i++) {
        id = ids[i];
        TruckLoadAsset(id);
        object = VehObjAlloc(gTruckModels[id].resource);
        if (!gTruckModels[id].cache)
            gTruckModels[id].loaded = AssetDescUnpack(gTruckModels[id].file, &gTruckModels[id].cache);
        object->asset = gTruckModels[id].loaded;
        cached = gTruckModels[id].cache;
        object->tag = (i << 16) | 0x2000;
        object->unk20 = 0;
        object->id = id;
        object->cache = cached;
        gRacerObjs[i] = object;
    }
    TruckAssetsClear();
    n = 4;
    if (count < 4) n = count;
    for (i = 0; i < n; i++) TruckLoadAsset(gRacerTrucks[i]);
}
