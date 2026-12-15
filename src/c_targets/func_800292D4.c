/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_object.h"
extern float RandSigned(void);
extern s32 RandRange(s32);

/* Straight-mover task: start distance 32000 + random 0..2400, speed 22 +- 10%,
   then ObjMoveStraight. */
void ObjMoveStraightTask(void)
{
    ObjMoveCtx *context = TASK_CTX(ObjMoveCtx);
    SceneObject *object = context->obj;

    context->distance = (s32)((float)RandRange(0x960) + 32000.0f);
    context->speed = (s32)((RandSigned() * 0.1f + 1.0f) * 22.0f);
    ObjMoveStraight(object, context);
}
