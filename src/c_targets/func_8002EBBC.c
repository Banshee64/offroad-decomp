/* kmc-flags: -g */
#include "offroad_object.h"
#include "offroad_race.h"

extern void ObjSoundZoneStep(void);

/* Finish the current context step: release the context's object (clearing
   its active flag) and schedule the next callback. */
void ObjSoundZoneTask(void)
{
    SoundZoneCtx *context = TASK_CTX(SoundZoneCtx);
    SceneObject *object;

    if (gGameMode != 3) {
        object = context->d.obj;
        if (object->task == (struct SceneTask *)context) {
            object->task = 0;
            context->d.obj->flags &= ~gObjFlagHasTask;
        }
        TaskSetNext(TASK_CTX(SoundZoneCtx)->callback, -1);
        return;
    }
    context->d.zone = 0;
    context->d.handle = 0;
    context->d.sound = 0;
    context->d.volume = 0;
    if (context->d.zones[context->d.zone].flags & 4) {
        context->d.wait = 0;
        context->d.target = context->d.obj->progress;
    }
    if (context->d.zones[context->d.zone].flags & 6) {
        SoundZoneCtx *current = TASK_CTX(SoundZoneCtx);
        SoundZoneCtx *owner;

        object = current->d.obj;
        owner = (SoundZoneCtx *)object->task;
        if (owner == current) {
            object->task = 0;
            owner->d.obj->flags &= ~gObjFlagHasTask;
        }
    }
    TaskSetNext((u32)ObjSoundZoneStep, 0);
}
