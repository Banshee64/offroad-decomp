/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    u8 unk0[0x10];
    float radius;
} Model;

typedef struct {
    u8 unk0[0x8];
    s32 unk8;
    u8 unkC[0x18 - 0xC];
    u32 unk18;
    s32 kind;
    u8 unk20[0x30 - 0x20];
    float x;
    float y;
    float z;
    s32 unk3C;
    u8 unk40[0x44 - 0x40];
    s32 unk44;
    void *unk48;
    u32 unk4C;
    u32 unk50;
    Model *model;
} Object;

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
extern Object *ObjAlloc(u32);
extern void ObjAddDormant(Object *);

/* Spawn `count` objects of `kind` in a ring around (x, z) on the ground
   found by CollGroundHeight (radius: model radius + 96, offsets from the
   gPickupRingX/gPickupRingZ tables, height following the ground normal in
   gPickupScratchVec). Returns the last object, or 0 if there is no ground or an
   allocation fails. */
Object *PickupSpawnRing(float x, float z, s32 key, s32 kind, u32 count)
{
    s32 none = -1;
    s32 zero = 0;
    s32 cell = key;
    float y;
    Object *obj;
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
        obj->unk8 = slot;
        obj->kind = kind;
        obj->unk3C = 0;
        obj->unk44 = 0;
        obj->unk18 = (gPickupCount << 24) | (cell << 16) | 0x800;
        obj->unk4C = gPickupTexels[kind];
        obj->unk48 = D_8007FDF0;
        obj->unk50 = gHudPalette;
        r = obj->model->radius + 96.0f;
        dx = gPickupRingX[i] * r;
        dz = r * gPickupRingZ[i];
        obj->x = x + dx;
        obj->y = y + inv * (dx * gPickupScratchVec[0] + dz * gPickupScratchVec[2]);
        obj->z = z + dz;
        ObjAddDormant(obj);
    }
    return obj;
}
