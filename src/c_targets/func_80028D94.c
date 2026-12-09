/* kmc-flags: -g */
#include "offroad_sound.h"
/* Wait until the object is flagged and within range, release it, then play its sound. */
extern u32 gObjFlagActive, gObjFlagHasTask;
extern void TaskWait(s32, s32), TaskExit(void);
extern s32 CameraProgressDelta(u32);
extern u32 *AnimFind(u32 *);
void ObjAwaitApproach(u32 *context, u32 *object)
{
    u32 *owner;
    s32 distance;
    do {
        TaskWait(0, 1);
        if (!(object[5] & gObjFlagActive)) continue;
        distance = CameraProgressDelta(object[8]);
        if ((s32)context[6] >= distance) break;
    } while (1);
    owner = AnimFind(object);
    object[5] &= ~gObjFlagHasTask;
    if (owner) owner[2] &= 0x7FFFFFFF;
    if (context[7]) SoundPlayScaled(context[7], context[8], 1.0f);
    object[22] = 0;
    TaskExit();
}
