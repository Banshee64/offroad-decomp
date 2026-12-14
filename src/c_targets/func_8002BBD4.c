/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
extern ObjPointPathCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gSpinPathPoints;
extern void ObjSpinPathStep(void);

/* Start the path follower on the gSpinPathPoints path (count, then points):
 * reset the timers, store the object's section byte, play sound 0x9C and
 * continue with ObjSpinPathStep after two ticks. */
void ObjSpinPathTask(void)
{
    ObjPointPathCtx *context = gCurrentTask;
    s32 *list = gSpinPathPoints;
    s32 count;
    SceneObject *object;

    context->timer = 0;
    context->idx = 0;
    count = list[0];
    context->points = (RacerVec3 *)&list[1];
    context->count = count;
    context->section = OBJ_SECTION(context->obj);
    context->groundKey = -1;
    context->groundHit = 0;
    object = context->obj;
    object->flags &= ~0x11;
    SoundPlayScaled(0x9C, 0xFF, 1.0f);
    TaskSetNext((u32)ObjSpinPathStep, 2);
}
