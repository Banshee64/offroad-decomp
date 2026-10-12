/* Parked non-matching draft (2026-10-12): asm_diff penalty 1815.
 * Logic matches; retail loads obj->model before the field stores and keeps
 * the 0x48/0x50/0x4C stores after word 0x18; float block schedules differ. */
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

extern float D_80088340[];
extern s32 D_80096984;
extern u32 D_8007FFE8[];
extern float D_8007FFF8[];
extern float D_8008000C[];
extern u32 D_8015E640[];
extern s32 D_800D52D0;
extern u32 D_800CF618;
extern u8 D_8007FDF0[];
extern float func_8003DA6C(float, float, s32 *, float *, s32 *, s32 *);
extern s32 func_8003E2C8(s32, s32);
extern float func_80042A30(float);
extern Object *func_80044510(u32);
extern void func_80044A50(Object *);

/* Spawn `count` objects of `kind` in a ring around (x, z) on the ground
   found by func_8003DA6C (radius: model radius + 96, offsets from the
   D_8007FFF8/D_8008000C tables, height following the ground normal in
   D_80088340). Returns the last object, or 0 if there is no ground or an
   allocation fails. */
Object *func_800460BC(float x, float z, s32 key, s32 kind, u32 count)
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
    Model *model;

    y = func_8003DA6C(x, z, &cell, D_80088340, &zero, &none);
    obj = 0;
    if (y == 1.17549421e-38f) {
        return 0;
    }
    i = 0;
    slot = func_8003E2C8(D_80096984, cell);
    inv = func_80042A30(D_80088340[1]);
    for (; i < count; i++) {
        obj = func_80044510(D_8007FFE8[kind]);
        if (obj == 0) {
            break;
        }
        model = obj->model;
        obj->unk8 = slot;
        obj->kind = kind;
        obj->unk3C = 0;
        obj->unk44 = 0;
        obj->unk18 = (D_800D52D0 << 24) | (cell << 16) | 0x800;
        obj->unk48 = D_8007FDF0;
        obj->unk50 = D_800CF618;
        obj->unk4C = D_8015E640[kind];
        r = model->radius + 96.0f;
        dx = D_8007FFF8[i] * r;
        dz = r * D_8008000C[i];
        obj->x = x + dx;
        obj->z = z + dz;
        obj->y = y + inv * (dx * D_80088340[0] + dz * D_80088340[2]);
        func_80044A50(obj);
    }
    return obj;
}
