/* kmc-flags: -g */
#include "offroad_types.h"
extern u32 *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern s32 *gSpawnerPath;
extern s32 gPathSpawnerSoundTimes[];
extern s32 gPathSpawnerDropTimes[];
extern s32 RaceAnyPlayerPast(s32);
extern void ObjPathSpawnerStep(void);

/* Path follower start: once RaceAnyPlayerPast accepts the object, point the
 * context at the gSpawnerPath path (count, then nodes), reset the timers,
 * store the object's section (tag byte 1) and continue with ObjPathSpawnerStep. */
void ObjPathSpawnerTask(void)
{
    if (RaceAnyPlayerPast(((s32 *)gCurrentTask[5])[8] - 0xE100) != 0) {
        u32 *context = gCurrentTask;
        s32 *list = gSpawnerPath;
        s32 count;
        u32 *object;

        context[6] = 0;
        context[9] = 0;
        count = list[0];
        context[7] = (u32)&list[1];
        context[8] = count;
        context[10] = ((u8 *)context[5])[0x19];
        context[12] = -1;
        context[13] = 1;
        context[14] = (u32)gPathSpawnerSoundTimes;
        context[11] = 0;
        context[15] = 0;
        context[16] = (u32)gPathSpawnerDropTimes;
        object = (u32 *)context[5];
        object[5] &= ~0x11;
        TaskSetNext((u32)ObjPathSpawnerStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask[1], 1);
}
