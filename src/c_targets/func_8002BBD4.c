/* kmc-flags: -g */
#include "offroad_sound.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *D_8006D484;
extern void ObjSpinPathStep(void);

/* Start the path follower on the D_8006D484 path (count, then nodes):
 * reset the timers, store the object's surface byte, play sound 0x9C and
 * continue with ObjSpinPathStep after two ticks. */
void ObjSpinPathTask(void)
{
    u32 *context = gCurrentTask;
    s32 *list = D_8006D484;
    s32 count;
    u32 *object;

    context[6] = 0;
    context[9] = 0;
    count = list[0];
    context[7] = (u32)&list[1];
    context[8] = count;
    context[10] = ((u8 *)context[5])[0x19];
    context[12] = -1;
    context[11] = 0;
    object = (u32 *)context[5];
    object[5] &= ~0x11;
    SoundPlayScaled(0x9C, 0xFF, 1.0f);
    TaskSetNext((u32)ObjSpinPathStep, 2);
}
