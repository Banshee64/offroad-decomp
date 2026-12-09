/* Object-thread task that cycles four states (two timed spins, a rise and
 * a fall with a spawned child that follows it) (752 bytes). Matching notes:
 * - The child position uses `AngleSinCos(r, &c)` (sine returned, cosine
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

extern Ctx *gCurrentTask; /* current scheduler context */
extern s32 gFrameTicks;
extern u8 D_801F1AD8[];
extern s32 gObjSheetData[2], gObjSheetTexels[2], gObjSheetPalettes[2];
extern Obj *ObjAlloc(void *);
extern void ObjAdd(Obj *);
extern void ObjFree(Obj *);
extern float AngleSinCos(s32, float *);
extern void TaskWait(s32, s32);

void ObjSpinWithChildTask(void)
{
    Ctx *ctx = gCurrentTask;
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
    TaskWait(0, 1);
    t = ctx->timer;
    if (t > 0) {
        t -= gFrameTicks;
        f = gFrameTicks;
        ctx->timer = t;
    } else {
        state++;
        state &= 3;
        ctx->state = state;
        switch (state) {
        case 0:
            n = ObjAlloc(D_801F1AD8);
            if (n != 0) {
                ctx->child = n;
                n->unk8 = obj->unk8;
                n->unk20 = obj->unk20;
                n->unk18 = obj->unk18;
                n->unk48 = gObjSheetData[1];
                n->unk4C = gObjSheetTexels[1];
                n->unk50 = gObjSheetPalettes[1];
                n->flags = 0x800;
                n->rotX = 0;
                n->rotZ = 0;
                ObjAdd(n);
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
                ObjFree(n);
            }
            break;
        }
        f = gFrameTicks;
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
    f = AngleSinCos(r, &c);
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
