/* PARKED near miss (2026-10-12): asm_diff penalty 1705. Structure is right (goto
 * coroutine loop, inline yield block). Remaining: retail stores the
 * address-taken temp t (sp+24) twice before the vel.x/vel.z stores in the
 * bounce block, init order of the lhu/cell split, and float/int register
 * choice around the ground test. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct {
    float x, y, z;
} Vec3f;

typedef struct {
    u8 pad0[8];
    s32 unk8;
} Thing;

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    u32 unk18;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    Vec3f pos;
    s32 rotX;
    s32 rotY;
    s32 rotZ;
    u8 pad48[0x10];
    void *task;
}; /* 0x5C bytes */

typedef struct Debris Debris;
struct Debris {
    u8 pad0[0x14];
    Obj *obj;
    Vec3f vel;
    Vec3f spin;
    s32 sound;
    s32 volume;
    s32 cell;
    Thing *unk3C;
    s32 unk40;
    float ground;
    Vec3f *unk48;
    float bounce;
    s32 unk50;
    s32 unk54;
}; /* 0x58 bytes */

extern Debris *D_80106000; /* current scheduler context */
extern s32 D_800969AC;
extern float D_8006D17C; /* gravity */
extern Vec3f D_8012C354;
extern s32 *D_80082784;
extern s32 D_8015E5DC[], D_80096984;
extern u32 D_8007F96C;
extern s32 func_8002837C(float *);
extern Vec3f *func_8004A238(Obj *);
extern float func_8003DE0C(float, float, s32 *, s32 *, Thing **, s32 *);
extern s32 func_8003E38C(Thing *, s32, s32, s32);
extern void func_80018238(s32, Obj *, s32);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);

void func_8004A87C(void)
{
    Debris *ctx = D_80106000;
    Obj *obj = ctx->obj;
    u32 hi;
    s32 cell;
    Vec3f *v;
    float dt;
    float t;

    hi = *(u16 *)&obj->unk18;
    obj->task = ctx;
    obj->flags |= 0x20000;
    ctx->cell = hi & 0xFF;
    hi &= 0xFF00;
    ctx->unk3C = 0;
    ctx->unk48 = 0;
    ctx->unk40 = -1;
    ctx->ground = 1.1754942e-38f;
    ctx->unk50 = 0;
    ctx->unk54 = 0;
    t = -ctx->vel.y * 0.2f;
    ctx->bounce = t;
loop:
    dt = D_800969AC;
    t = dt * ctx->spin.x;
    obj->rotX += func_8002837C(&t);
    t = dt * ctx->spin.y;
    obj->rotY += func_8002837C(&t);
    t = dt * ctx->spin.z;
    obj->rotZ += func_8002837C(&t);
    obj->pos.x += dt * ctx->vel.x;
    t = dt * ctx->vel.y;
    obj->pos.y += t;
    t = dt * -D_8006D17C;
    ctx->vel.y += t;
    obj->pos.z += dt * ctx->vel.z;
    v = func_8004A238(obj);
    ctx->unk48 = v;
    D_8012C354.x = v->x;
    D_8012C354.y = v->y;
    D_8012C354.z = v->z;
    D_80082784[ctx->cell]--;
    t = func_8003DE0C(obj->pos.x, obj->pos.z, &ctx->cell, D_8015E5DC, &ctx->unk3C, &ctx->unk40);
    if (t != 1.1754942e-38f) {
        ctx->ground = t;
        obj->unk8 = func_8003E38C(ctx->unk3C, D_80096984, ctx->cell, obj->unk8);
    } else {
        ctx->unk3C = 0;
        ctx->unk40 = -1;
    }
    cell = ctx->cell;
    D_80082784[cell]++;
    obj->unk18 = ((cell | hi) << 16) | 0x8000;
    if ((s32)ctx->unk3C < 0) {
        obj->unk20 = ctx->unk3C->unk8;
    }
    if (ctx->ground == 1.1754942e-38f) {
        ctx->ground = 1e-5f;
    }
    t = ctx->ground;
    t -= D_8012C354.y + obj->pos.y;
    if (t >= 0.0f) goto hit;
yield:
    func_80043FBC(0, 1);
    goto loop;
hit:
    obj->pos.y = (t += obj->pos.y);
    if (ctx->vel.y >= 0.0f) goto yield;
    if (ctx->sound > 0) {
        func_80018238(ctx->sound, obj, ctx->volume);
    }
    if ((ctx->volume -= 16) < 32) {
        ctx->volume = 32;
    }
    ctx->vel.x *= 0.75f;
    ctx->vel.z *= 0.75f;
    ctx->bounce *= 0.75f;
    ctx->vel.y = ctx->bounce;
    if (ctx->vel.y + ctx->vel.y > D_8006D17C) goto yield;
    obj->task = 0;
    obj->flags &= ~0x20000;
    obj->flags &= ~D_8007F96C;
    func_80043FF0();
}
