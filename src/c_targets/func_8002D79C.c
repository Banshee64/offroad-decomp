/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    Vec3f pos;
    Vec3f rot;
} PathNode; /* 24 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x4];
    s32 unk10;
    u32 unk14;
    u32 unk18;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    void *unk48;
    void *unk4C;
    void *unk50;
    u8 pad54[0x4];
    s32 unk58;
}; /* 0x5C bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    s32 timer;
    PathNode *path;
    volatile s32 count; /* volatile: retail reloads it for the last-node index */
    s32 idx;
    s32 unk28;
    Thing *unk2C;
    s32 unk30;
    s32 sound;
}; /* 0x38 bytes */

extern Ctx *D_80106000; /* current scheduler context */
extern u32 D_8007F96C;
extern s32 D_8006D464, D_80096984;
extern s32 func_8002A788(s32, float, s32);
extern void func_8004C658(Obj *);
extern void func_8004C468(Obj *);
extern float func_8003DE0C(float, float, s32 *, s32, Thing **, s32 *);
extern s32 func_8003E38C(Thing *, s32, s32, s32);
extern s32 func_80006C10(s32);
extern s32 func_800476BC(s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Ground-following object task (sibling of func_8002DB68): ends when
 * func_8002A788 reports the object expired, otherwise snaps the object to
 * the surface, starts sound 141 once it is within 12800 units, and stores
 * the surface cell in bits 16-23 of unk18. One register variable holds
 * both the expiry result and the 0x80000000 mask, as in retail. */
void func_8002D79C(void)
{
    float t;
    s32 type;
    register u32 bits;
    s32 unused[2];

    bits = func_8002A788(2, 0.5f, 5);
    if (bits != 0) {
        D_80106000->obj->unk14 &= ~D_8007F96C;
        D_80106000->obj->unk58 = 0;
        func_8004C658(D_80106000->obj);
        func_80043EBC(D_80106000->callback, -1);
        return;
    }
    if (func_8003DE0C(D_80106000->obj->pos.x, D_80106000->obj->pos.z, &D_80106000->unk28, D_8006D464, &D_80106000->unk2C, &D_80106000->unk30) != 1.1754942e-38f) {
        type = func_8003E38C(D_80106000->unk2C, D_80096984, D_80106000->unk28, D_80106000->obj->unk10);
        bits = 0x80000000;
        if (type < 0 && !(D_80106000->obj->unk10 & bits)) {
            func_8004C468(D_80106000->obj);
        }
        if (D_80106000->obj->unk10 & bits) {
            if (D_80106000->obj->unk10 != type) {
                D_80106000->obj->unk8 = D_80106000->obj->unk10;
            }
        }
        D_80106000->obj->unk10 = type;
        D_80106000->obj->unk20 = D_80106000->unk2C->unk8;
    }
    t = func_80006C10(D_80106000->obj->unk20);
    if (t > 0.0f) {
        t *= 0.5f;
    }
    if (D_80106000->sound == 0) {
        if (t < 0.0f ? -t < 12800.0f : t < 12800.0f) {
            D_80106000->sound = func_800476BC(141);
        }
    }
    D_80106000->obj->unk18 &= 0xFF00FFFF;
    D_80106000->obj->unk18 |= D_80106000->unk28 << 16;
    func_80043EBC(D_80106000->callback, 1);
}
