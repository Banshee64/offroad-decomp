/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    float x, y, z;
    float dist; /* cumulative distance along the path */
} PathNode; /* 16 bytes */

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0xC];
    u32 unk18;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
}; /* 0x48 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    u8 pad18[0x4];
    s32 unk1C;
    u8 pad20[0x8];
    Thing *unk28;
    float speed;
    s32 unk30;
    s32 unk34;
    s32 count;
    PathNode *path;
    s32 idx;
}; /* 0x44 bytes */

extern Ctx *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern float *D_8007F8A8; /* 3x4 matrix */
extern Vec3f *D_8007F87C;
extern s32 *D_80082784;
extern s32 D_8006D464, D_80096984;
extern float func_80042A30(float);
extern s32 func_80042868(float, float);
extern s32 func_80042600(float);
extern void func_800433A4(s32 *, float *);
extern float func_8003DA6C(float, float, s32 *, s32, Thing **, s32 *);
extern s32 func_8003E38C(Thing *, s32, s32, s32);
extern s32 func_80006C10(s32);
extern void func_80043E28(void (*)(void), u32);
extern void func_8002B4BC(void), func_8002B824(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Path-driving object task: projects the object onto the current segment
   of its 16-byte node path (func_80042A30 = reciprocal), advances past
   nodes it has overrun, aims the object along the segment, banks it
   (rotZ, clamped to +-40 degrees) toward the average heading change of the
   next nodes, moves it by speed * frame count along its forward vector,
   then updates its ground cell and starts func_8002B824 once when near.
   Hands over to func_8002B4BC at the end of the path. */
void func_8002ACC8(void)
{
    PathNode *path;
    float a;
    float d;
    float s;
    s32 i;

    if (D_80106000->idx >= D_80106000->count - 1) {
        func_80043EBC((u32)func_8002B4BC, 0);
        return;
    }
    path = D_80106000->path;
    D_8007F87C[0].x = path[D_80106000->idx + 1].x - path[D_80106000->idx].x;
    D_8007F87C[0].y = path[D_80106000->idx + 1].y - path[D_80106000->idx].y;
    D_8007F87C[0].z = path[D_80106000->idx + 1].z - path[D_80106000->idx].z;
    D_8007F87C[1].x = D_80106000->obj->pos.x - path[D_80106000->idx].x;
    D_8007F87C[1].y = D_80106000->obj->pos.y - 320.0f - path[D_80106000->idx].y;
    D_8007F87C[1].z = D_80106000->obj->pos.z - path[D_80106000->idx].z;
    a = path[D_80106000->idx + 1].dist - path[D_80106000->idx].dist;
    d = (D_8007F87C[0].x * D_8007F87C[1].x + D_8007F87C[0].y * D_8007F87C[1].y + D_8007F87C[0].z * D_8007F87C[1].z) * func_80042A30(a) - a;
    if (d >= 0.0f) {
        if (++D_80106000->idx >= D_80106000->count - 1) {
            func_80043EBC((u32)func_8002B4BC, 0);
            return;
        }
        while ((a = path[D_80106000->idx + 1].dist - path[D_80106000->idx].dist) <= d) {
            d -= a;
            if (++D_80106000->idx >= D_80106000->count - 1) {
                func_80043EBC((u32)func_8002B4BC, 0);
                return;
            }
        }
        D_8007F87C[0].x = path[D_80106000->idx + 1].x - path[D_80106000->idx].x;
        D_8007F87C[0].y = path[D_80106000->idx + 1].y - path[D_80106000->idx].y;
        D_8007F87C[0].z = path[D_80106000->idx + 1].z - path[D_80106000->idx].z;
    }
    D_80106000->obj->rotY = func_80042868(D_8007F87C[0].x, D_8007F87C[0].z);
    D_80106000->obj->rotX = func_80042600(D_8007F87C[0].y * func_80042A30(a));
    a = 0.0f;
    if (D_80106000->idx + 3 < D_80106000->count - 1) {
        i = D_80106000->idx - 1;
        if (i > 0) {
            D_8007F87C[0].x = path[i + 1].x - path[i].x;
            D_8007F87C[0].z = path[i + 1].z - path[i].z;
            a = (float)func_80042868(D_8007F87C[0].x, D_8007F87C[0].z) - (float)D_80106000->obj->rotY + a;
            for (i = 1; i < 3; i++) {
                D_8007F87C[0].x = path[D_80106000->idx + i + 1].x - path[D_80106000->idx + i].x;
                D_8007F87C[0].z = path[D_80106000->idx + i + 1].z - path[D_80106000->idx + i].z;
                a += (float)func_80042868(D_8007F87C[0].x, D_8007F87C[0].z) - (float)D_80106000->obj->rotY;
            }
            a *= 0.33333f;
        }
    }
    if (a > 2147483648.0f) {
        a -= 4294967296.0f;
    } else if (a < -2147483648.0f) {
        a += 4294967296.0f;
    }
    i = D_800969AC * 59652325;
    if (a > 0.0f) {
        if ((D_80106000->obj->rotZ += i) > 0x1C71C728) {
            D_80106000->obj->rotZ = 0x1C71C728;
        }
    } else if (a < 0.0f) {
        if ((D_80106000->obj->rotZ -= i) < (s32)0xE38E38D8) {
            D_80106000->obj->rotZ = 0xE38E38D8;
        }
    } else if (D_80106000->obj->rotZ >= i) {
        D_80106000->obj->rotZ -= i;
    } else if (D_80106000->obj->rotZ <= -i) {
        D_80106000->obj->rotZ += i;
    } else {
        D_80106000->obj->rotZ = 0;
    }
    func_800433A4(&D_80106000->obj->rotX, D_8007F8A8);
    s = D_800969AC * D_80106000->speed;
    if (d > 0.0f) {
        s += d;
        D_80106000->obj->pos.x = path[D_80106000->idx].x + D_8007F8A8[2] * s;
        D_80106000->obj->pos.y = path[D_80106000->idx].y + 320.0f + D_8007F8A8[6] * s;
        D_80106000->obj->pos.z = path[D_80106000->idx].z + D_8007F8A8[10] * s;
    } else {
        D_80106000->obj->pos.x += D_8007F8A8[2] * s;
        D_80106000->obj->pos.y += D_8007F8A8[6] * s;
        D_80106000->obj->pos.z += D_8007F8A8[10] * s;
    }
    D_80082784[D_80106000->unk1C]--;
    if (func_8003DA6C(D_80106000->obj->pos.x, D_80106000->obj->pos.z, &D_80106000->unk1C, D_8006D464, &D_80106000->unk28, &D_80106000->unk34) != 1.1754942e-38f) {
        D_80106000->obj->unk8 = func_8003E38C(D_80106000->unk28, D_80096984, D_80106000->unk1C, D_80106000->obj->unk8);
        D_80106000->obj->unk20 = D_80106000->unk28->unk8;
    }
    if (D_80106000->unk30 == 0 && func_80006C10(D_80106000->obj->unk20) < 19200) {
        D_80106000->unk30 = 1;
        func_80043E28(func_8002B824, 0x2800);
    }
    D_80106000->obj->unk18 &= 0xFF00FFFF;
    D_80106000->obj->unk18 |= D_80106000->unk1C << 16;
    D_80082784[D_80106000->unk1C]++;
    func_80043EBC(D_80106000->callback, 1);
}
