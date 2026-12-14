/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_sound.h"
/* Wait until the object is flagged and within range, release it, then play its sound. */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern void TaskWait(s32, s32), TaskExit(void);
extern s32 CameraProgressDelta(s32);
extern AnimState *AnimFind(SceneObject *);
void ObjAwaitApproach(ObjApproachCtx *context, SceneObject *object)
{
    AnimState *owner;
    s32 distance;
    do {
        TaskWait(0, 1);
        if (!(object->flags & gObjFlagActive)) continue;
        distance = CameraProgressDelta(object->progress);
        if (context->range >= distance) break;
    } while (1);
    owner = AnimFind(object);
    object->flags &= ~gObjFlagHasTask;
    if (owner) owner->timer &= 0x7FFFFFFF;
    if (context->sound) SoundPlayScaled(context->sound, context->volume, 1.0f);
    object->task = 0;
    TaskExit();
}
