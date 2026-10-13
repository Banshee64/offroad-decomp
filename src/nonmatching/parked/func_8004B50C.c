/* Parked non-matching draft (2026-10-13): asm_diff penalty 475.
 * Control flow and registers mostly match (goto loop entered at step:,
 * v and h reused like retail a0/f6). Remaining: scheduling of the
 * 0x5C andi, the height store before the func_8003E38C args, and the
 * final cell rebuild (retail ors into a0 in place). Sibling: 8004BD6C. */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x8];
    s32 unk8;
    u8 padC[0x8];
    u32 flags;
    union {
        s32 word;
        u16 half;
    } cell;
    u8 pad1C[0x14];
    float x;
    float y;
    float z;
    u8 pad3C[0x1C];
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
    u8 pad24[0x14];
    s32 cell;
    s32 unk3C;
    s32 unk40;
    float height;
    s32 unk48;
    float unk4C;
    u8 pad50[0xC];
    s32 unk5C;
}; /* 0x60 bytes */

extern Ctx *D_80106000;
extern s32 D_800969AC;
extern s32 D_8006DA10;
extern float D_8006D17C;
extern u32 D_8007F95C, D_8007F96C;
extern s32 *D_80082784;
extern s32 D_80096984;
extern s32 D_8015E5DC;
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern void func_8004C658(Obj *);
extern float func_8003DE0C(float, float, s32 *, s32 *, s32 *, s32 *);
extern s32 func_8003E38C(s32, s32, s32, s32);

void func_8004B50C(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    u32 hi;
    u32 v;
    float dt;
    float h;

    v = obj->cell.half;
    obj->ctx = ctx;
    obj->flags |= 0x20000;
    hi = v;
    v &= 0xFF;
    hi &= 0xFF00;
    ctx->cell = v;
    ctx->unk3C = 0;
    ctx->unk48 = 0;
    ctx->height = 1.1754942e-38f;
    ctx->unk40 = -1;
    h = ctx->vy;
    ctx->unk4C = h;
    goto step;
loop:
    func_80043FBC(0, 1);
    v = obj->unk5C;
    if ((v & 0x60000000) == 0x60000000) {
        u32 n = (s32)(v & 0xFF00) >> 8;

        if (n < (v & 0xFF)) {
            obj->unk5C = ((v - n) & 0xFF) | (v & ~0xFF);
        }
    }
    if (!(obj->flags & D_8007F95C)) {
        if (D_8006DA10 == 1) {
            obj->ctx = 0;
            obj->flags &= ~D_8007F96C;
            func_8004C658(obj);
            func_80043FF0();
        } else {
            if (ctx->unk5C == 1) {
                obj->ctx = 0;
                obj->flags &= ~D_8007F96C;
                func_8004C658(obj);
                func_80043FF0();
            }
            ctx->unk5C = 1;
        }
    } else {
        ctx->unk5C = 0;
    }
step:
    dt = D_800969AC;
    obj->x += dt * ctx->vx;
    h = dt * ctx->vy;
    obj->y += h;
    h = -D_8006D17C;
    h *= dt;
    h *= 0.33f;
    obj->y += h;
    obj->z += dt * ctx->vz;
    D_80082784[ctx->cell]--;
    h = func_8003DE0C(obj->x, obj->z, &ctx->cell, &D_8015E5DC, &ctx->unk3C, &ctx->unk40);
    if (h != 1.1754942e-38f) {
        ctx->height = h;
        obj->unk8 = func_8003E38C(ctx->unk3C, D_80096984, ctx->cell, obj->unk8);
    } else {
        ctx->unk3C = 0;
        ctx->unk40 = -1;
    }
    v = ctx->cell;
    D_80082784[v]++;
    obj->cell.word = v = ((v | hi) << 16) | 0x8000;
    goto loop;
}
