/* kmc-flags: -g */
#include "offroad_scene.h"

extern float gPickupScratchVec[];
extern s32 gCollHitCellIndex;
extern u32 gPickupTemplates[];
extern float gPickupRingX[];
extern float gPickupRingZ[];
extern u32 gPickupPaletteBases[];
extern s32 gPickupCount;
extern u32 gHudImageBase;
extern u8 gPickupPaletteTable[];
extern float CollGroundHeight(float, float, s32 *, float *, s32 *, s32 *);
extern s32 ObjFindTagged(s32, s32);
extern float FloatRecipSafe(float);
extern SceneObject *ObjAlloc(u32);
extern void ObjAddDormant(SceneObject *);

/* Spawn `count` objects of `kind` in a ring around (x, z) on the ground
   found by CollGroundHeight (radius: model radius + 96, offsets from the
   gPickupRingX/gPickupRingZ tables, height following the ground normal in
   gPickupScratchVec). Returns the last object, or 0 if there is no ground or an
   allocation fails. */
SceneObject *PickupSpawnRing(float x, float z, s32 startCell, s32 kind, u32 count)
{
    s32 none = -1;
    s32 zero = 0;
    s32 cell = startCell;
    float y;
    SceneObject *obj;
    u32 i;
    s32 slot;
    float invNormalY;
    float radius;
    float dx;
    float dz;

    y = CollGroundHeight(x, z, &cell, gPickupScratchVec, &zero, &none);
    obj = 0;
    if (y == 1.17549421e-38f) {
        return 0;
    }
    i = 0;
    slot = ObjFindTagged(gCollHitCellIndex, cell);
    invNormalY = FloatRecipSafe(gPickupScratchVec[1]);
    for (; i < count; i++) {
        obj = ObjAlloc(gPickupTemplates[kind]);
        if (obj == 0) {
            break;
        }
        obj->slot = slot;
        obj->kind = kind;
        obj->angle[0] = 0;
        obj->angle[2] = 0;
        obj->tag = (gPickupCount << 24) | (cell << 16) | 0x800;
        obj->paletteBase = gPickupPaletteBases[kind];
        obj->paletteTable = (s32)gPickupPaletteTable;
        obj->imageBase = gHudImageBase;
        radius = obj->model->max.x + 96.0f;
        dx = gPickupRingX[i] * radius;
        dz = radius * gPickupRingZ[i];
        obj->pos.x = x + dx;
        obj->pos.y = y + invNormalY * (dx * gPickupScratchVec[0] + dz * gPickupScratchVec[2]);
        obj->pos.z = z + dz;
        ObjAddDormant(obj);
    }
    return obj;
}
