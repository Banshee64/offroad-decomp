/* kmc-flags: -g */
/* Start behaviour task gObjBehaviorTasks[index] (task class group) for an object and
   link the two (task->obj, object->task); when no task is free, clear the
   object's gObjFlagHasTask. Returns the task or 0. */
#include "offroad_object.h"
extern u32 gObjFlagHasTask, gObjBehaviorTasks[];
extern void *TaskCreateRaw(u32, u32);
SceneTask *ObjStartThread(SceneObject *object, u32 index, u32 group)
{
    SceneTask *task = TaskCreateRaw(gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (task == 0) {
        object->flags &= ~gObjFlagHasTask;
        return 0;
    }
    task->obj = object;
    object->task = task;
    return task;
}
