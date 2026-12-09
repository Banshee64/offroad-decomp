/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask;
extern u32 gObjFlagHasTask;
extern s16 *gSoundSlotsPtr;
/* 36-byte schedule records; context[7]/[8] and state[2]/[3] name a table and index. */
typedef struct { u32 id; u32 flags; u32 data[7]; } Record;
extern void TaskSetNext(u32,s32),MusicVolumeRestoreTask(void);
void ObjSoundZoneEnd(void)
{
    u32 *context=gCurrentTask;
    /* Retain this state block even if a callback replaces the live context. */
    u32 *state=context+5;
    u32 handle;
    if(!(((Record *)(unsigned long)context[7])[context[8]].flags&4)){
        u32 *object=(u32 *)(unsigned long)context[5];
        u32 *linked=(u32 *)(unsigned long)object[22];
        if(linked==context){
            u32 *owner;
            object[22]=0;
            owner=(u32 *)(unsigned long)linked[5];
            owner[5]&=~gObjFlagHasTask;
        }
    }
    handle=state[5];
    if(handle){
        if(state[6]==(u32)(s32)gSoundSlotsPtr[handle*8+1])SoundStopSlot(handle);
        if((((Record *)(unsigned long)state[2])[state[3]].flags&2) && gSoundSlotsPtr[0]<gMusicStartVolume){
            gCurrentTask[3]|=1;
            TaskSetNext((u32)(unsigned long)MusicVolumeRestoreTask,0);
            return;
        }
    }
    TaskSetNext(gCurrentTask[1],-1);
}
