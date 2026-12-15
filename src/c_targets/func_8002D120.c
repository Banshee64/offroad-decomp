/* kmc-flags: -g */
#include "offroad_object.h"

/* Free the object (and end the task) once the last-placed racer is more than one
   section past the object's section (the task's section); until then wait a frame. */
void ObjFreeWhenAllPassed(void)
{
    if ((s32)TASK_CTX(ObjToppleCtx)->section < gRacersByPlace[gNumRacers - 1]->section - 1) {
        SceneObject *object = TASK_CTX(ObjToppleCtx)->obj;

        object->flags &= ~gObjFlagHasTask;
        TASK_CTX(ObjToppleCtx)->obj->task = 0;
        ObjFree(TASK_CTX(ObjToppleCtx)->obj);
        TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, -1);
        return;
    }
    TaskSetNext(TASK_CTX(ObjToppleCtx)->callback, 1);
}
