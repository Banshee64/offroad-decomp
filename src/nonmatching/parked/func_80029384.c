/* PARKED draft (2026-10-12): asm_diff penalty 4285 (first attempt; endless coroutine). */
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
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    s32 unk48;
    s32 unk4C;
    s32 unk50;
}; /* 0x54 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x14];
    Obj *obj;
    Obj *child;
    s32 timer;
    s32 state;
    s32 height;
}; /* 0x28 bytes */

extern Ctx *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern u8 D_801F1AD8[];
extern s32 D_800907F0[2], D_80105F64[2], D_8009697C[2];
extern Obj *func_80044510(void *);
extern void func_80044894(Obj *);
extern void func_8004C658(Obj *);
extern float func_800421A8(s32, float *);
extern void func_80043FBC(s32, s32);

void func_80029384(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    s32 state;
    s32 t;
    s32 step;
    float f;
    float c;
    Obj *o;

    obj->flags = (obj->flags & ~1) | 0x10;
    ctx->timer = 0;
    ctx->child = 0;
    state = 3;
    ctx->state = state;
    obj->rotY += 0xBE93E93E;
loop:
    func_80043FBC(0, 1);
    t = ctx->timer;
    if (t > 0) {
        t -= D_800969AC;
        f = D_800969AC;
        ctx->timer = t;
    } else {
        state = (state + 1) & 3;
        ctx->state = state;
        switch (state) {
        case 0:
            o = func_80044510(D_801F1AD8);
            if (o != 0) {
                ctx->child = o;
                o->unk8 = obj->unk8;
                o->unk20 = obj->unk20;
                o->unk18 = obj->unk18;
                o->unk48 = D_800907F0[1];
                o->unk4C = D_80105F64[1];
                o->flags = 0x800;
                o->rotX = 0;
                o->rotZ = 0;
                o->unk50 = D_8009697C[1];
                func_80044894(o);
            }
            ctx->height = -2372;
            ctx->timer = t + 30;
            break;
        case 1:
            ctx->timer = t + 60;
            break;
        case 2:
            ctx->timer = t + 30;
            break;
        default:
            ctx->timer = t + 60;
            if (ctx->child != 0) {
                o = ctx->child;
                ctx->child = 0;
                func_8004C658(o);
            }
            break;
        }
        f = D_800969AC;
    }
    step = f * -36586760.0f;
    if (state & 1) {
        if (state == 3) {
            obj->rotY += step;
            goto loop;
        }
        obj->rotY -= step;
    } else {
        if (state == 0) {
            f = 76.5333328f;
        } else {
            f = -76.5333328f;
        }
        c = ctx->height;
        c += f;
        ctx->height = c;
    }
    f = ctx->height + 2168.0f;
    o = ctx->child;
    if (o == 0) {
        goto loop;
    }
    o->pos.y = f + obj->pos.y;
    o->rotY = obj->rotY;
    f = func_800421A8(obj->rotY, &c);
    o->pos.x = c * 1474.29602f + obj->pos.x + f * -20.7609997f;
    f *= 1474.29602f;
    c *= -20.7609997f;
    o->pos.z = obj->pos.z - f + c;
    goto loop;
}
