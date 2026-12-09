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

extern Ctx *gCurrentTask;
extern u32 gPropFallStartClear, gObjFlagHasAnim, gPropFallEndClear, gObjFlagHasTask;
extern s32 gPropKnockedAngle[];
extern u32 gPropKnockedBits[];
extern s32 gFrameTicks;
extern float AngleSinCosLerp(s32, float *);
extern s32 MathAngleFromFloat(float *);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void AnimStop(Obj *);

/* The address-taken c and step are one-element arrays: as arrays their
   stack slots keep their order against the pointer loads, as in retail.
   One int (`bit`) also carries the moved x/z results. */
void PropFallAngledTask(void)
{
    Ctx *ctx = gCurrentTask;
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

    t = gPropFallStartClear;
    id = obj->id;
    t = ~t;
    obj->flags &= t;
    angle = ctx->u18.angle;
    gPropKnockedAngle[id] = angle;
    bit = id & 0x1F;
    diff = obj->angle - angle;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    id >>= 5;
    gPropKnockedBits[id] |= mask;
    s = AngleSinCosLerp(diff, c);
    x = obj->x;
    z = obj->z;
    gCurrentTask->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    d = gCurrentTask->u18.dist += step[0];
    step[0] = c[0] * d * 11930465.0f;
    bit = x - MathAngleFromFloat(step);
    obj->x = bit;
    step[0] = s * d * 11930465.0f;
    bit = z - MathAngleFromFloat(step);
    obj->z = bit;
    if (!(d >= 90.0f)) {
        TaskWait(0, 1);
        goto loop;
    }
    if (obj->flags & gObjFlagHasAnim) {
        AnimStop(obj);
    }
    obj->ctx = 0;
    obj->flags &= ~gPropFallEndClear;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
