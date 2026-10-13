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
extern s32 D_800969AC;
extern Vec3f D_80090468;
extern u32 D_8007F96C, D_8007F95C;
extern s32 D_800971C0;
extern Vec3f *D_8007F87C;
extern s32 D_8006D464, D_80096984;
extern u8 D_801EC91C[], D_801E44C0[];
extern void *D_800903EC, *D_80102118;
extern void func_8004C658(Obj *);
extern void func_8004C468(Obj *);
extern float func_8003DE0C(float, float, s32 *, s32, Thing **, s32 *);
extern s32 func_8003E38C(Thing *, s32, s32, s32);
extern s32 func_80006C10(s32);
extern s32 func_800475D4(s32, s32, float);
extern Obj *func_8002A404(void *, s32);
extern void func_80043EBC(u32 callback, s32 delay);

/* Path-follower object task: advances along a 24-byte node path at half a
   node per tick, interpolating the object's position and wrapped rotation
   (degrees -> binary angle) between nodes, snaps it to the ground/surface
   (func_8003DE0C/func_8003E38C), plays a sound while near, and spawns a
   marker object (func_8002A404) every 32 nodes. At the last node it stores
   the final position in D_80090468, frees the object and ends the task. */
void func_8002DB68(void)
{
    s32 step = 0;
    PathNode *n;
    float t;
    s32 type;
    Obj *o;
    register u32 mask;
    s32 unused[2];

    D_80106000->timer += D_800969AC;
    while (D_80106000->timer >= 2) {
        D_80106000->timer -= 2;
        D_80106000->idx++;
        if (step == 0 && D_80106000->idx >= 97) {
            step = -1;
        } else if (!(D_80106000->idx & 0x1F)) {
            step = 1;
        }
    }
    n = D_80106000->path;
    if (D_80106000->idx >= D_80106000->count - 1) {
        n += D_80106000->count - 1;
        D_80090468.x = n->pos.x;
        D_80090468.y = n->pos.y;
        D_80090468.z = n->pos.z;
        D_80106000->obj->unk14 &= ~D_8007F96C;
        D_80106000->obj->unk58 = 0;
        D_800971C0 = 1;
        func_8004C658(D_80106000->obj);
        func_80043EBC(D_80106000->callback, -1);
        return;
    }
    n += D_80106000->idx;
    D_8007F87C->x = n[1].pos.x - n->pos.x;
    D_8007F87C->y = n[1].pos.y - n->pos.y;
    D_8007F87C->z = n[1].pos.z - n->pos.z;
    t = D_80106000->timer * 0.5f;
    D_80106000->obj->pos.x = n->pos.x + t * D_8007F87C->x;
    D_80106000->obj->pos.y = n->pos.y + t * D_8007F87C->y;
    D_80106000->obj->pos.z = n->pos.z + t * D_8007F87C->z;
    D_8007F87C->x = n[1].rot.x - n->rot.x;
    D_8007F87C->z = n[1].rot.z - n->rot.z;
    while (D_8007F87C->x > 180.0f) {
        D_8007F87C->x -= 360.0f;
    }
    while (D_8007F87C->x < -180.0f) {
        D_8007F87C->x += 360.0f;
    }
    while (D_8007F87C->z > 180.0f) {
        D_8007F87C->z -= 360.0f;
    }
    while (D_8007F87C->z < -180.0f) {
        D_8007F87C->z += 360.0f;
    }
    D_8007F87C->x = n->rot.x + t * D_8007F87C->x;
    D_8007F87C->z = n->rot.z + t * D_8007F87C->z;
    D_80106000->obj->rotX = D_8007F87C->x * 11930465.0f;
    D_80106000->obj->rotZ = D_8007F87C->z * 11930465.0f;
    t = D_800969AC * 71582792.0f;
    D_80106000->obj->rotY += (s32)t;
    if (func_8003DE0C(D_80106000->obj->pos.x, D_80106000->obj->pos.z, &D_80106000->unk28, D_8006D464, &D_80106000->unk2C, &D_80106000->unk30) != 1.1754942e-38f) {
        type = func_8003E38C(D_80106000->unk2C, D_80096984, D_80106000->unk28, D_80106000->obj->unk10);
        mask = 0x80000000;
        if (type < 0 && !(D_80106000->obj->unk10 & mask)) {
            func_8004C468(D_80106000->obj);
        }
        if (D_80106000->obj->unk10 & mask) {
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
        if (t < 0.0f ? -t < 25600.0f : t < 25600.0f) {
            D_80106000->sound = func_800475D4(156, 255, 1.0f);
        }
    }
    D_80106000->obj->unk18 &= 0xFF00FFFF;
    D_80106000->obj->unk18 |= D_80106000->unk28 << 16;
    if (step > 0) {
        o = func_8002A404(D_801EC91C, D_80106000->unk28);
        if (o != 0) {
            if (D_80106000->obj->unk14 & D_8007F95C) {
                func_800475D4(48, 255, 1.0f);
            }
            n -= 2;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->unk48 = D_801E44C0;
            o->unk4C = D_800903EC;
            o->unk50 = D_80102118;
        }
    } else if (step < 0) {
        o = func_8002A404(D_801EC91C, D_80106000->unk28);
        if (o != 0) {
            n -= 1;
            o->pos.x = n->pos.x;
            o->pos.y = n->pos.y;
            o->pos.z = n->pos.z;
            o->unk48 = D_801E44C0;
            o->unk4C = D_800903EC;
            o->unk50 = D_80102118;
        }
    }
    func_80043EBC(D_80106000->callback, 1);
}
