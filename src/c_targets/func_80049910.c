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

/* The address-taken c and step are one-element arrays: as arrays their
   stack slots keep their order against the pointer loads, as in retail.
   One int (`bit`) also carries the moved x/z results. */
void func_80049910(void)
{
    Ctx *ctx = D_80106000;
    Obj *obj = ctx->obj;
    u32 id;
    s32 bit;
    u32 mask;
    u32 t;
    s32 diff;
    s32 angle;
    s32 x, z;
    float c[1];
    float s;
    float step[1];
    float d;

    t = D_8007F9A8;
    id = obj->id;
    t = ~t;
    obj->flags &= t;
    angle = ctx->u18.angle;
    D_80100200[id] = angle;
    bit = id & 0x1F;
    diff = obj->angle - angle;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    id >>= 5;
    D_80101F90[id] |= mask;
    s = func_8004239C(diff, c);
    x = obj->x;
    z = obj->z;
    D_80106000->u18.dist = 0;
loop:
    step[0] = D_800969AC;
    step[0] *= 9.0f;
    d = D_80106000->u18.dist += step[0];
    step[0] = c[0] * d * 11930465.0f;
    bit = x - func_8002837C(step);
    obj->x = bit;
    step[0] = s * d * 11930465.0f;
    bit = z - func_8002837C(step);
    obj->z = bit;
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
