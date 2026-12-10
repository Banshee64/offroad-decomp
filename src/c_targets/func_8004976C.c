/* kmc-flags: -g */
/* Thread that swings an object's angle through 90 degrees (9 per tick of
   gFrameTicks), first recording the start angle in gPropKnockedAngle and the bit
   in gPropKnockedBits, then clears the thread. Same shape as PropFallAngledTask; the
   angle-unit factor sits in its own local k, whose line break gives the
   extra hazard nop after its mtc1. */
#include "offroad_scene.h"


typedef struct {
    u8 pad0[0x14];
    SceneObject *obj;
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
extern s32 MathAngleFromFloat(float *);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void AnimStop(SceneObject *);

void PropFallTask(void)
{
    Ctx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    u32 id;
    s32 bit;
    s32 x;
    float step[1];
    float d;
    float k;

    obj->flags &= ~gPropFallStartClear;
    id = OBJ_KIND_HI(obj);
    obj->angle[1] = gPropKnockedAngle[id] = ctx->u18.angle;
    bit = id & 0x1F;
    if (bit > 0) {
        bit = 1 << bit;
    } else {
        bit = 1 >> bit;
    }
    id >>= 5;
    gPropKnockedBits[id] |= bit;
    x = obj->angle[0];
    gCurrentTask->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    k = 11930465.0f;
    d = gCurrentTask->u18.dist += step[0];
    step[0] = d * k;
    bit = x - MathAngleFromFloat(step);
    obj->angle[0] = bit;
    if (!(d >= 90.0f)) {
        TaskWait(0, 1);
        goto loop;
    }
    if (obj->flags & gObjFlagHasAnim) {
        AnimStop(obj);
    }
    obj->task = 0;
    obj->flags &= ~gPropFallEndClear;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
