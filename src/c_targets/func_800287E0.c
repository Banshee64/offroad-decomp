/* kmc-flags: -g */
#include "offroad_object.h"
/* Spawn the indexed child task for object; on failure clear its mask bits. */
extern u32 gObjFlagHasTask, gObjBehaviorTasks[];
extern void *TaskCreate(u32, u32);
SceneTask *ObjStartTask(SceneObject *object, u32 index, u32 group)
{
    SceneTask *child = TaskCreate(gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (child == 0) {
        object->flags &= ~gObjFlagHasTask;
        return 0;
    }
    child->obj = object;
    object->task = child;
    return child;
}
