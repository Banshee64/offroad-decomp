/* Parked non-matching draft (2026-10-13): asm_diff penalty 635.
 * Remaining: obj->id load placement, the address-taken step store
 * timing (retail stores it right after the multiply) and the register
 * used for x - func_8002837C(). */
/* kmc-flags: -g */
#include "offroad_types.h"

typedef struct Obj Obj;
struct Obj {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x4];
    u16 id;
    u8 pad1E[0x1E];
    s32 x;
    s32 angle;
    s32 z;
    u8 pad48[0x10];
    void *ctx;
    u8 pad5C[0x4];
}; /* 0x60 bytes */

typedef struct {
    u8 pad0[0x14];
    Obj *obj;
    union {
        s32 angle;
        float dist;
    } u18;
} Ctx;

extern Ctx *D_80106000;
extern u32 D_8007F9A8, D_8007F970, D_8007F9AC, D_8007F96C;
extern s32 D_80100200[];
extern u32 D_80101F90[];
extern s32 D_800969AC;
extern float func_8004239C(s32, float *);
extern s32 func_8002837C(float *);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern void func_80004278(Obj *);

void func_80049910(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    u32 id;
    s32 bit;
    u32 mask;
    s32 diff;
    s32 x, z;
    float c, s;
    float step;
    float d;

    id = obj->id;
    obj->flags &= ~D_8007F9A8;
    diff = ctx->u18.angle;
    D_80100200[id] = diff;
    diff = obj->angle - diff;
    bit = id & 0x1F;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    D_80101F90[id >> 5] |= mask;
    s = func_8004239C(diff, &c);
    x = obj->x;
    z = obj->z;
    D_80106000->u18.dist = 0;
loop:
    step = D_800969AC;
    step *= 9.0f;
    d = D_80106000->u18.dist += step;
    step = c * d * 11930465.0f;
    obj->x = x - func_8002837C(&step);
    step = s * d * 11930465.0f;
    obj->z = z - func_8002837C(&step);
    if (!(d >= 90.0f)) {
        func_80043FBC(0, 1);
        goto loop;
    }
    if (obj->flags & D_8007F970) {
        func_80004278(obj);
    }
    obj->ctx = 0;
    obj->flags &= ~D_8007F9AC;
    obj->flags &= ~D_8007F96C;
    func_80043FF0();
}
