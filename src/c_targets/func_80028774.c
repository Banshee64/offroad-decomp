/* kmc-flags: -g */
/* Start behaviour task gObjBehaviorTasks[index] (task class group) for an object and
   link the two (task word 5, object word 22); when no task is free, clear the
   object's gObjFlagHasTask. Returns the task or 0. */
#include "offroad_types.h"
extern u32 gObjFlagHasTask, gObjBehaviorTasks[];
extern u32 *TaskCreateRaw(u32, u32);
u32 *ObjStartThread(u32 *object, u32 index, u32 group)
{
    u32 *task = TaskCreateRaw(gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (task == 0) {
        object[5] &= ~gObjFlagHasTask;
        return 0;
    }
    task[5] = (u32)object;
    object[22] = (u32)task;
    return task;
}
