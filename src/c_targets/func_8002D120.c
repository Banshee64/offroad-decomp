/* kmc-flags: -g */
#include "offroad_object.h"
extern ObjToppleCtx *gCurrentTask; /* current scheduler context */
extern void TaskSetNext(u32 callback, s32 delay);
extern u32 gObjFlagHasTask;
extern s32 gNumRacers;
extern Racer *gRacersByPlace[];
extern void ObjFree(SceneObject *);

/* Free the object (and end the task) once the last-placed racer is more than one
   section past the object's section (the task's section); until then wait a frame. */
void ObjFreeWhenAllPassed(void)
{
    if ((s32)gCurrentTask->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = gCurrentTask->obj;

        object->flags &= ~gObjFlagHasTask;
        gCurrentTask->obj->task = 0;
        ObjFree(gCurrentTask->obj);
        TaskSetNext(gCurrentTask->callback, -1);
        return;
    }
    TaskSetNext(gCurrentTask->callback, 1);
}
