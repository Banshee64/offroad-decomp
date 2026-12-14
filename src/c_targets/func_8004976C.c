/* kmc-flags: -g */
/* Thread that swings an object's angle through 90 degrees (9 per tick of
   gFrameTicks), first recording the start angle in gPropKnockedAngle and the bit
   in gPropKnockedBits, then clears the thread. Same shape as PropFallAngledTask; the
   angle-unit factor sits in its own local degToAngle, whose line break gives the
   extra hazard nop after its mtc1. */
#include "offroad_object.h"

extern PropFallCtx *gCurrentTask;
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
    PropFallCtx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    u32 id;
    s32 bit;
    s32 startPitch;
    float step[1];
    float swept;
    float degToAngle;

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
    startPitch = obj->angle[0];
    gCurrentTask->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    degToAngle = 11930465.0f;
    swept = gCurrentTask->u18.dist += step[0];
    step[0] = swept * degToAngle;
    bit = startPitch - MathAngleFromFloat(step);
    obj->angle[0] = bit;
    if (!(swept >= 90.0f)) {
        TaskWait(0, 1);
        goto loop; /* as a C loop, loop optimisation changes the code */
    }
    if (obj->flags & gObjFlagHasAnim) {
        AnimStop(obj);
    }
    obj->task = 0;
    obj->flags &= ~gPropFallEndClear;
    obj->flags &= ~gObjFlagHasTask;
    TaskExit();
}
