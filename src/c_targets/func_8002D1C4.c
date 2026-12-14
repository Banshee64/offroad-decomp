/* kmc-flags: -g */
#include "offroad_object.h"

extern ObjPathSpawnerCtx *gCurrentTask; /* current scheduler context */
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
    if (RaceAnyPlayerPast(gCurrentTask->path.obj->progress - 0xE100) != 0) {
        ObjPathSpawnerCtx *context = gCurrentTask;
        s32 *list = gSpawnerPath;
        s32 count;
        SceneObject *object;

        context->path.timer = 0;
        context->path.idx = 0;
        count = list[0];
        context->path.path = (TrackObjKey *)&list[1];
        context->path.count = count;
        context->path.section = OBJ_SECTION(context->path.obj);
        context->path.groundKey = -1;
        context->path.sound = 1;
        context->soundTimes = gPathSpawnerSoundTimes;
        context->path.groundHit = 0;
        context->shedding = 0;
        context->dropTimes = gPathSpawnerDropTimes;
        object = context->path.obj;
        object->flags &= ~0x11;
        TaskSetNext((u32)ObjPathSpawnerStep, 0);
        return;
    }
    TaskSetNext(gCurrentTask->path.callback, 1);
}
