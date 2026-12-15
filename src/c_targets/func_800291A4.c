/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_draw.h"
extern float gStraightFlipShift;
extern float RandSigned(void);
extern float RandAbs(void);
extern s32 RandRange(s32);

/* Straight-mover task: start distance 22400 + random 0..4800; half the time (fresh
   random seed from the clock) move the object gStraightFlipShift along its heading
   and turn it round; speed 23.5 +- 25%, then ObjMoveStraight. */
void ObjMoveStraightFlipTask(void)
{
    ObjMoveCtx *context = TASK_CTX(ObjMoveCtx);
    SceneObject *object = context->obj;
    float yawCos;
    float x;

    context->distance = (s32)((float)RandRange(0x12C0) + 22400.0f);
    RandSetIndex(TimeGetLow32());
    if (!(RandAbs() < 0.5f)) {
        float z;

        x = object->pos.x + gStraightFlipShift * AngleSinCosLerp(object->angle[1], &yawCos);
        z = object->pos.z + gStraightFlipShift * yawCos;

        object->angle[1] -= 0x80000000;
        object->pos.x = x;
        yawCos = z;
        object->pos.z = z;
    }
    x = RandSigned() * 0.25f + 1.0f;
    x *= 23.5f;
    context->speed = (s32)x;
    ObjMoveStraight(object, context);
}
