/* Parked non-matching draft (2026-10-18): kscore 28 lines (asm_diff 920 before).
 * The spawned object stores now match (unk50 before flags). Left: retail
 * reloads c (sp+0x10) before the o->pos.x store, so at CSE time something
 * kills c while sched still sees no conflict; no source form found. That also
 * moves f from f12 to retail f10.
 * 2026-10-19: CSE (cse.c invalidate_memory) drops an entry on an in-struct
 * varying store only if the entry itself is in_struct; the flag comes from
 * the MEM that created the entry (the first read of c after the call).
 * sched (true_dependence) lets a scalar fixed-address load pass an
 * in-struct varying store. So retail's pattern needs an in-struct first
 * read of c and a scalar second read. `float c[1]` gives the reload but
 * after the store (both reads in-struct); `*c` is in-struct too.
 * 2026-10-22 (pass 28): 34 -> 17 with `float *cp = &c;` declared at the top
 * and the first read of c through it (func_800421A8(r, cp), then
 * *cp * 1474.29602f): retail's reload of c and its f10. Left: cp lives across
 * the loop and calls, so it takes s4 (extra save/restore, 0(s4) for
 * 16(sp)). Whether the alias is the original form is open. */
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
    float *cp = &c;
    float *pos;
    Obj *o;
    Obj *n;
    s32 r;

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
        state++;
        state &= 3;
        ctx->state = state;
        switch (state) {
        case 0:
            n = func_80044510(D_801F1AD8);
            if (n != 0) {
                ctx->child = n;
                n->unk8 = obj->unk8;
                n->unk20 = obj->unk20;
                n->unk18 = obj->unk18;
                n->unk48 = D_800907F0[1];
                n->unk4C = D_80105F64[1];
                n->unk50 = D_8009697C[1];
                n->flags = 0x800;
                n->rotX = 0;
                n->rotZ = 0;
                func_80044894(n);
            }
            t += 30;
            ctx->height = -2372;
            ctx->timer = t;
            break;
        case 1:
            t += 60;
            ctx->timer = t;
            break;
        case 2:
            t += 30;
            ctx->timer = t;
            break;
        default:
            n = ctx->child;
            t += 60;
            ctx->timer = t;
            if (n != 0) {
                ctx->child = 0;
                func_8004C658(n);
            }
            break;
        }
        f = D_800969AC;
    }
    f *= -36586760.0f;
    step = f;
    if (state & 1) {
        if (state == 3) {
            goto add;
        }
        step = obj->rotY - step;
        obj->rotY = step;
    } else {
        f = 76.5333328f;
        c = ctx->height;
        if (state != 0) {
            f = -76.5333328f;
        }
        c = c + f;
        ctx->height = c;
    }
    f = ctx->height + 2168.0f;
    o = ctx->child;
    if (o == 0) {
        goto loop;
    }
    f += obj->pos.y;
    o->pos.y = f;
    r = obj->rotY;
    o->rotY = r;
    f = func_800421A8(r, cp);
    o->pos.x = *cp * 1474.29602f + obj->pos.x + f * -20.7609997f;
    f *= 1474.29602f;
    c *= -20.7609997f;
    o->pos.z = obj->pos.z - f + c;
    goto loop;
add:
    step += obj->rotY;
    obj->rotY = step;
    goto loop;
}
