/* kmc-flags: -g */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_object.h"
extern u32 gObjFlagHasTask;
extern void ObjFree(SceneObject *);
extern void TaskExit(void);

/* Detach the object from its task (clear gObjFlagHasTask and the task link), free
   it and end the calling task. */
void ObjFreeAndExit(SceneObject *object)
{
    object->flags &= ~gObjFlagHasTask;
    object->task = 0;
    ObjFree(object);
    TaskExit();
}
