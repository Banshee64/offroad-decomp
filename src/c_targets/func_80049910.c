/* kmc-flags: -g */
#include "offroad_object.h"

extern PropFallCtx *gCurrentTask;
extern u32 gPropFallStartClear, gObjFlagHasAnim, gPropFallEndClear, gObjFlagHasTask;
extern s32 gPropKnockedAngle[];
extern u32 gPropKnockedBits[];
extern s32 gFrameTicks;
extern float AngleSinCosLerp(s32, float *);
extern s32 MathAngleFromFloat(float *);
extern void TaskWait(s32, s32);
extern void TaskExit(void);
extern void AnimStop(SceneObject *);

/* Task: like PropFallTask, records the knock, then tilts pitch and roll by
   cos/sin of the hit angle against the prop's yaw through 90 degrees (9 per
   tick) and exits.
   The address-taken cosine and step are one-element arrays: as arrays their
   stack slots keep their order against the pointer loads, as in retail.
   One int (`bit`) also carries the moved pitch/roll results. */
void PropFallAngledTask(void)
{
    PropFallCtx *ctx = gCurrentTask;
    SceneObject *obj = ctx->obj;
    u32 id;
    s32 bit;
    u32 mask;
    u32 clearMask;
    s32 diff;
    s32 angle;
    s32 startPitch, startRoll;
    float cosine[1];
    float sine;
    float step[1];
    float swept;

    clearMask = gPropFallStartClear;
    id = OBJ_KIND_HI(obj);
    clearMask = ~clearMask;
    obj->flags &= clearMask;
    angle = ctx->u18.angle;
    gPropKnockedAngle[id] = angle;
    bit = id & 0x1F;
    diff = obj->angle[1] - angle;
    if (bit > 0) {
        mask = 1 << bit;
    } else {
        mask = 1 >> bit;
    }
    id >>= 5;
    gPropKnockedBits[id] |= mask;
    sine = AngleSinCosLerp(diff, cosine);
    startPitch = obj->angle[0];
    startRoll = obj->angle[2];
    gCurrentTask->u18.dist = 0;
loop:
    step[0] = gFrameTicks;
    step[0] *= 9.0f;
    swept = gCurrentTask->u18.dist += step[0];
    step[0] = cosine[0] * swept * 11930465.0f;
    bit = startPitch - MathAngleFromFloat(step);
    obj->angle[0] = bit;
    step[0] = sine * swept * 11930465.0f;
    bit = startRoll - MathAngleFromFloat(step);
    obj->angle[2] = bit;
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
