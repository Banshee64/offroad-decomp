/* kmc-flags: -g */
#include "offroad_sound.h"
#include "offroad_object.h"
extern SoundZoneCtx *gCurrentTask;
extern u32 gObjFlagHasTask;
extern s16 *gSoundSlotsPtr;
/* The zone table and index are read through the task and through state. */
extern void TaskSetNext(u32,s32),MusicVolumeRestoreTask(void);
void ObjSoundZoneEnd(void)
{
    SoundZoneCtx *context=gCurrentTask;
    /* Retain this state block even if a callback replaces the live context. */
    SoundZoneState *state=&context->d;
    u32 handle;
    if(!(context->d.zones[context->d.zone].flags&4)){
        SceneObject *object=context->d.obj;
        SoundZoneCtx *linked=(SoundZoneCtx *)object->task;
        if(linked==context){
            SceneObject *owner;
            object->task=0;
            owner=linked->d.obj;
            owner->flags&=~gObjFlagHasTask;
        }
    }
    handle=state->handle;
    if(handle){
        if(state->sound==gSoundSlotsPtr[handle*8+1])SoundStopSlot(handle);
        if((state->zones[state->zone].flags&2) && gSoundSlotsPtr[0]<gMusicStartVolume){
            gCurrentTask->classMask|=1;
            TaskSetNext((u32)(unsigned long)MusicVolumeRestoreTask,0);
            return;
        }
    }
    TaskSetNext(gCurrentTask->callback,-1);
}
