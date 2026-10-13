/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
    u8 pad54[0x4];
    struct Debris *debris;
}; /* 0x5C bytes */

typedef struct Debris Debris;
struct Debris {
    u8 pad0[0x14];
    Obj *obj;
    Vec3f vel;
    float unk24;
    float unk28;
    float unk2C;
    s32 unk30;
    s32 unk34;
}; /* 0x38 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x4];
    u32 callback;
    u8 pad8[0xC];
    Obj *obj;
    float speed;
    float angle;
    s32 bounces;
    s32 unk24;
    s32 sound;
}; /* 0x2C bytes */

extern Ctx *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern float *D_8007F8A8; /* 3x4 matrix */
extern Vec3f *D_8007F87C;
extern s32 D_8006D498[], D_8006D4C4[];
extern s32 D_800907F0[2], D_80105F64[2], D_8009697C[2];
extern s32 *D_80082784;
extern u32 D_8007F96C, D_8007F95C;
extern void func_800433A4(s32 *, float *);
extern Obj *func_80044510(s32);
extern void func_80044894(Obj *);
extern Debris *func_80043CF0(void (*)(void), u32);
extern float func_800421A8(s32, float *);
extern float func_80046888(void);
extern Obj *func_8002A404(s32, s32);
extern s32 func_800475D4(s32, s32, float);
extern void func_8004A87C(void), func_8002D120(void);
extern void func_80043EBC(u32 callback, s32 delay);

/* Falling/bouncing object task: integrates the context's fall speed into a
   binary-angle tilt (rotX). On each impact (angle below -60 degrees) it
   computes the impact point from the object's matrix, spawns the debris
   objects listed in D_8006D498 ({model, heading} pairs, 0-terminated)
   with func_8004A87C motion tasks, kicks the already-spawned pieces in
   D_8006D4C4, and bounces back with -0.15x speed until the bounce count
   runs out, then hands over to func_8002D120. */
void func_8002CB20(void)
{
    s32 i;
    s32 *p;
    s32 model;
    s32 angle;
    Obj *o;
    Debris *d;
    float *m;

    for (i = 0; i < D_800969AC; i++) {
        if ((D_80106000->speed -= 596523.25f) < -71582792.0f) D_80106000->speed = -71582792.0f;
        if ((D_80106000->angle += D_80106000->speed) < -715827904.0f) {
            D_80106000->angle = -715827904.0f;
            D_80106000->obj->rotX = 0xD5555540;
            func_800433A4(&D_80106000->obj->rotX, D_8007F8A8);
            m = D_8007F8A8;
            D_8007F87C->x = m[0] * 0.0f + m[1] * 3840.0f + m[2] * 1280.0f + D_80106000->obj->pos.x;
            D_8007F87C->y = m[4] * 0.0f + m[5] * 3840.0f + m[6] * 1280.0f + D_80106000->obj->pos.y;
            D_8007F87C->z = m[8] * 0.0f + m[9] * 3840.0f + m[10] * 1280.0f + D_80106000->obj->pos.z;
            p = D_8006D498;
            while ((model = *p++) != 0) {
                angle = D_80106000->obj->rotY - 0x80000000 + *p++;
                o = func_80044510(model);
                if (o == 0) {
                    continue;
                }
                o->pos = *D_8007F87C;
                o->rotX = 0;
                o->rotY = 0;
                o->rotZ = 0;
                o->unk8 = D_80106000->obj->unk8;
                o->unk20 = D_80106000->obj->unk20;
                o->unk18 = D_80106000->obj->unk18;
                o->unk1C = 7;
                o->unk48 = D_800907F0[1];
                o->unk4C = D_80105F64[1];
                o->unk50 = D_8009697C[1];
                o->flags |= 0x10801000;
                func_80044894(o);
                D_80082784[D_80106000->unk24]++;
                d = func_80043CF0(func_8004A87C, 0x2800);
                if (d == 0) {
                    continue;
                }
                o->flags |= D_8007F96C;
                o->debris = d;
                d->obj = o;
                d->vel.x = func_800421A8(angle, &d->vel.z) * 39.111111f;
                d->vel.z *= 39.111111f;
                d->vel.y = -31.288889f;
                d->unk24 = func_80046888() * 59652324.0f;
                d->unk28 = func_80046888() * 59652324.0f;
                d->unk2C = func_80046888() * 59652324.0f;
                d->unk30 = 417;
                d->unk34 = 255;
                o->pos.x += D_800969AC * d->vel.x;
                o->pos.y += D_800969AC * d->vel.y;
                o->pos.z += D_800969AC * d->vel.z;
            }
            p = D_8006D4C4;
            while ((model = *p++) != 0) {
                angle = D_80106000->obj->rotY - 0x80000000 + *p++;
                o = func_8002A404(model, D_80106000->unk24);
                if (o == 0) {
                    continue;
                }
                o->pos = *D_8007F87C;
                o->unk4C += 32;
                d = o->debris;
                if (d == 0) {
                    continue;
                }
                d->vel.x = func_800421A8(angle, &d->vel.z) * 62.577778f;
                d->vel.z *= 62.577778f;
                o->pos.x += D_800969AC * d->vel.x;
                o->pos.z += D_800969AC * d->vel.z;
            }
            if (--D_80106000->bounces > 0) {
                D_80106000->speed *= -0.15f;
            } else {
                func_80043EBC((u32)func_8002D120, 0);
                return;
            }
        } else {
            D_80106000->obj->rotX = D_80106000->angle;
        }
    }
    if (D_80106000->sound == 0 && D_80106000->angle < -477218592.0f && (D_80106000->obj->flags & D_8007F95C)) {
        D_80106000->sound = func_800475D4(228, 255, 1.0f);
    }
    func_80043EBC(D_80106000->callback, 1);
}
