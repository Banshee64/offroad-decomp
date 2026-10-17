/* Parked non-matching draft (2026-10-17): asm_diff 220 (from 440).
 * Structure matches (goto loops; v and h reused like retail s0/f4; the
 * uninitialised spawned test reproduces retail s3; cell masked in place and
 * the tag built in place; h carries the 4x vx product; D_80096984 read as an
 * array element keeps the height store first). Left: ground/unk8 take v0/a1
 * where retail has v1/v0 with a later move a1,v0 (the unk8 value prefers a1
 * from the call copy; ground prefers v0). Siblings 8004B50C and 8004B7D8
 * are matched. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Obj Obj;
struct Obj {
    u32 type;
    u8 pad4[0x4];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    s32 cell;
    u8 pad1C[0x4];
    s32 unk20;
    u8 pad24[0xC];
    float x;
    float y;
    float z;
    s32 unk3C;
    s32 rotY;
    s32 unk44;
    u8 pad48[0x10];
    struct Ctx *ctx;
    u32 unk5C;
}; /* 0x60 bytes */

typedef struct Ctx Ctx;
struct Ctx {
    u8 pad0[0x14];
    Obj *obj;
    float vx;
    float vy;
    float vz;
    u8 pad24[0xC];
    s32 spawn;
    s32 misses;
    s32 cell;
    Obj *ground;
    s32 unk40;
    float height;
    s32 unk48;
    float unk4C;
    u8 pad50[0x10];
}; /* 0x60 bytes */

extern Ctx *D_80106000;
extern s32 D_800969AC;
extern u32 D_8007F96C, D_8007F998, D_8007F9A0;
extern s32 D_80096984[];
extern s32 D_8015E5DC;
extern s32 D_800827D0[];
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern void func_8004C658(Obj *);
extern float func_800421A8(s32, float *);
extern s32 func_8003249C(s32, s32);
extern float func_8003DE0C(float, float, s32 *, s32 *, Obj **, s32 *);
extern s32 func_8003E38C(Obj *, s32, s32, s32);
extern void func_80018238(s32, Obj *, s32);
extern Obj *func_80044510(s32);
extern void func_80044894(Obj *);

void func_8004BD6C(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    Obj *ground;
    Obj *spawned;
    u32 cell;
    u32 hi;
    s32 v;
    s32 n;
    float dt;
    float h;

    obj->ctx = ctx;
    h = func_800421A8(obj->rotY, &ctx->vx) * 26.0f;
    ctx->vz = h;
    ctx->misses = 0;
    h = ctx->vx;
    h *= -26.0f;
    ctx->vx = h;
    cell = *(u16 *)&obj->cell;
    ctx->ground = 0;
    ctx->unk48 = 0;
    ctx->height = 1.1754942e-38f;
    ctx->unk40 = -1;
    ctx->spawn = -1;
    hi = cell;
    cell &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = cell;
    h = ctx->vy;
    ctx->unk4C = h;
wait:
    func_80043FBC(0, 1);
    v = 0x8980;
    if (func_8003249C(obj->unk20 - v, obj->unk20 + 0x1130) == 0) {
        goto wait;
    }
loop:
    {
        dt = D_800969AC;
        obj->x += dt * ctx->vx;
        obj->z += dt * ctx->vz;
        h = func_8003DE0C(obj->x, obj->z, &ctx->cell, &D_8015E5DC, &ctx->ground, &ctx->unk40);
        if (h != 1.1754942e-38f) {
            ctx->height = h;
            obj->unk8 = func_8003E38C(ctx->ground, D_80096984[0], ctx->cell, obj->unk8);
        } else {
            ctx->ground = 0;
            ctx->unk40 = -1;
            if (++ctx->misses >= 11) {
                goto done;
            }
        }
        cell = ctx->cell;
        cell |= hi;
        cell <<= 16;
        cell |= 0x8000;
        obj->cell = cell;
        v = (s32)ctx->ground;
        if (v < 0) {
            ground = (Obj *)v;
            obj->unk20 = ground->unk8;
            v = ctx->spawn;
            if (v < 0) {
                if ((ground->type & D_8007F998) && func_8003249C(obj->unk20 - 0x1900, obj->unk20) != 0) {
                    h = ctx->vx * 4.0f;
                    ctx->vx = h;
                    ctx->vz *= 4.0f;
                    v = obj->unk20;
                    obj->unk20 = v - 0x1900;
                    func_80018238(0xC9, obj, 0xFF);
                    obj->unk20 = v;
                }
            } else if (spawned->type & D_8007F9A0) {
                /* Retail tests spawned before assigning it (s3 holds the
                   object spawned on an earlier frame). */
                n = D_800827D0[v];
                v++;
                v &= 3;
                ctx->spawn = v;
                spawned = func_80044510(n);
                spawned->unk8 = obj->unk8;
                spawned->cell = obj->cell;
                spawned->unk20 = obj->unk20;
                spawned->x = obj->x;
                spawned->y = obj->y;
                spawned->z = obj->z;
                spawned->unk3C = 0;
                spawned->rotY = 0;
                spawned->unk44 = 0;
                func_80044894(spawned);
            }
        }
        h = ctx->height;
        obj->y = h;
        func_80043FBC(0, 1);
        goto loop;
    }
done:
    obj->ctx = 0;
    obj->flags &= ~D_8007F96C;
    func_8004C658(obj);
    func_80043FF0();
}
