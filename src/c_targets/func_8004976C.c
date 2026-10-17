/* kmc-flags: -g */
/* Thread that swings an object's angle through 90 degrees (9 per tick of
   D_800969AC), first recording the start angle in D_80100200 and the bit
   in D_80101F90, then clears the thread. Same shape as func_80049910; the
   angle-unit factor sits in its own local k, whose line break gives the
   extra hazard nop after its mtc1. */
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
extern s32 func_8002837C(float *);
extern void func_80043FBC(s32, s32);
extern void func_80043FF0(void);
extern void func_80004278(Obj *);

void func_8004976C(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    u32 id;
    s32 bit;
    s32 x;
    float step[1];
    float d;
    float k;

    obj->flags &= ~D_8007F9A8;
    id = obj->id;
    obj->angle = D_80100200[id] = ctx->u18.angle;
    bit = id & 0x1F;
    if (bit > 0) {
        bit = 1 << bit;
    } else {
        bit = 1 >> bit;
    }
    id >>= 5;
    D_80101F90[id] |= bit;
    x = obj->x;
    D_80106000->u18.dist = 0;
loop:
    step[0] = D_800969AC;
    step[0] *= 9.0f;
    k = 11930465.0f;
    d = D_80106000->u18.dist += step[0];
    step[0] = d * k;
    bit = x - func_8002837C(step);
    obj->x = bit;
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
