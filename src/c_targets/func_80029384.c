/* Object-thread task that cycles four states (two timed spins, a rise and
 * a fall with a spawned child that follows it) (752 bytes). Matching notes:
 * - The child position uses `func_800421A8(r, &c)` (sine returned, cosine
 *   through c). The first read of c goes into x, which is then reassigned
 *   (`x = c; x *= K; x += ...`): CSE drops the c equivalence when x changes,
 *   so `c *= -20.761f` reloads c from the stack as retail does.
 * - `f = obj->pos.z - f; f += c;` reuses f (global pseudo): the subtraction
 *   then cannot tie to the loaded pos.z temp and lands in f's f10.
 */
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
    float x;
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
    f = func_800421A8(r, &c);
    x = c;
    x *= 1474.29602f;
    x += obj->pos.x;
    x += f * -20.7609997f;
    o->pos.x = x;
    f *= 1474.29602f;
    c *= -20.7609997f;
    f = obj->pos.z - f;
    f += c;
    o->pos.z = f;
    goto loop;
add:
    step += obj->rotY;
    obj->rotY = step;
    goto loop;
}
