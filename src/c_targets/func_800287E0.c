/* kmc-flags: -g */
#include "offroad_types.h"
/* Spawn the indexed child task for object; on failure clear its mask bits. */
extern u32 gObjFlagHasTask, gObjBehaviorTasks[];
extern u32 *TaskCreate(u32, u32);
u32 *ObjStartTask(u32 *object, u32 index, u32 group)
{
    u32 *child = TaskCreate(gObjBehaviorTasks[index], (group << 16) | 0xA00);
    if (child == 0) {
        object[5] &= ~gObjFlagHasTask;
        return 0;
    }
    child[5] = (u32)(unsigned long)object;
    object[22] = (u32)(unsigned long)child;
    return child;
}
