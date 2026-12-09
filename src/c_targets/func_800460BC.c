/* kmc-flags: -g */
#include "offroad_scene.h"

struct SceneModel {
    u8 unk0[0x10];
    float radius;
};

extern float gPickupScratchVec[];
extern s32 gCollHitCellIndex;
extern u32 gPickupTemplates[];
extern float gPickupRingX[];
extern float gPickupRingZ[];
extern u32 gPickupTexels[];
extern s32 gPickupCount;
extern u32 gHudPalette;
extern u8 D_8007FDF0[];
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
SceneObject *PickupSpawnRing(float x, float z, s32 key, s32 kind, u32 count)
{
    s32 none = -1;
    s32 zero = 0;
    s32 cell = key;
    float y;
    SceneObject *obj;
    u32 i;
    s32 slot;
    float inv;
    float r;
    float dx;
    float dz;

    y = CollGroundHeight(x, z, &cell, gPickupScratchVec, &zero, &none);
    obj = 0;
    if (y == 1.17549421e-38f) {
        return 0;
    }
    i = 0;
    slot = ObjFindTagged(gCollHitCellIndex, cell);
    inv = FloatRecipSafe(gPickupScratchVec[1]);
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
        obj->image = gPickupTexels[kind];
        obj->sheet = (s32)D_8007FDF0;
        obj->palette = gHudPalette;
        r = obj->model->radius + 96.0f;
        dx = gPickupRingX[i] * r;
        dz = r * gPickupRingZ[i];
        obj->pos.x = x + dx;
        obj->pos.y = y + inv * (dx * gPickupScratchVec[0] + dz * gPickupScratchVec[2]);
        obj->pos.z = z + dz;
        ObjAddDormant(obj);
    }
    return obj;
}
